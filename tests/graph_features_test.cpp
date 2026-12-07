#include "Graph.h"
#include "GuiState.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>

namespace
{
bool containsPathNode(const std::vector<int>& path, int nodeId)
{
    return std::find(path.begin(), path.end(), nodeId) != path.end();
}

bool scheduleContainsOrder(const DeliveryRouteResult& route, int orderId)
{
    return std::any_of(route.schedule.begin(), route.schedule.end(),
                       [orderId](const DeliveryOrderTiming& timing) {
                           return timing.orderId == orderId;
                       });
}

bool nearlyEqual(double left, double right)
{
    return std::abs(left - right) < 1e-9;
}

bool sameDeliveryRoute(const DeliveryRouteResult& left, const DeliveryRouteResult& right)
{
    if (left.reachable != right.reachable ||
        left.timeWindowFeasible != right.timeWindowFeasible ||
        !nearlyEqual(left.totalWeight, right.totalWeight) ||
        !nearlyEqual(left.totalTravelTime, right.totalTravelTime) ||
        !nearlyEqual(left.departureTime, right.departureTime) ||
        !nearlyEqual(left.completionTime, right.completionTime) ||
        !nearlyEqual(left.totalWaitTime, right.totalWaitTime) ||
        !nearlyEqual(left.totalPenalty, right.totalPenalty) ||
        left.lateOrderCount != right.lateOrderCount || left.weightType != right.weightType ||
        left.returnStartIndex != right.returnStartIndex || left.path != right.path ||
        left.visitOrder != right.visitOrder || left.schedule.size() != right.schedule.size())
    {
        return false;
    }

    for (size_t i = 0; i < left.schedule.size(); ++i)
    {
        const DeliveryOrderTiming& leftTiming = left.schedule[i];
        const DeliveryOrderTiming& rightTiming = right.schedule[i];
        if (leftTiming.orderId != rightTiming.orderId ||
            leftTiming.destinationId != rightTiming.destinationId ||
            !nearlyEqual(leftTiming.arrivalTime, rightTiming.arrivalTime) ||
            !nearlyEqual(leftTiming.serviceStartTime, rightTiming.serviceStartTime) ||
            !nearlyEqual(leftTiming.earliestTime, rightTiming.earliestTime) ||
            !nearlyEqual(leftTiming.latestTime, rightTiming.latestTime) ||
            !nearlyEqual(leftTiming.waitTime, rightTiming.waitTime) ||
            !nearlyEqual(leftTiming.penalty, rightTiming.penalty) ||
            leftTiming.urgent != rightTiming.urgent || leftTiming.status != rightTiming.status)
        {
            return false;
        }
    }

    return true;
}

bool sameVehicleExecution(const VehicleExecutionState& left, const VehicleExecutionState& right)
{
    return left.active == right.active && left.warehouseId == right.warehouseId &&
           left.currentNodeId == right.currentNodeId &&
           nearlyEqual(left.currentTime, right.currentTime) &&
           nearlyEqual(left.currentLoad, right.currentLoad) &&
           left.nextVisitIndex == right.nextVisitIndex &&
           left.currentPathIndex == right.currentPathIndex &&
           left.deliveredOrderCount == right.deliveredOrderCount &&
           left.totalOrderCount == right.totalOrderCount &&
           left.traveledPath == right.traveledPath;
}

bool sameOrders(const std::vector<Order>& left, const std::vector<Order>& right)
{
    if (left.size() != right.size())
        return false;

    for (size_t i = 0; i < left.size(); ++i)
    {
        if (left[i].id != right[i].id ||
            left[i].destinationId != right[i].destinationId ||
            !nearlyEqual(left[i].quantity, right[i].quantity) ||
            !nearlyEqual(left[i].earliestTime, right[i].earliestTime) ||
            !nearlyEqual(left[i].latestTime, right[i].latestTime) ||
            left[i].urgent != right[i].urgent || left[i].delivered != right[i].delivered)
        {
            return false;
        }
    }

    return true;
}

double pendingOrderQuantity(const std::vector<Order>& orders)
{
    double total = 0.0;
    for (const Order& order : orders)
    {
        if (!order.delivered)
            total += order.quantity;
    }
    return total;
}

void assertGraphStateMatches(const Graph& graph, const std::vector<Order>& ordersBefore,
                             const DeliveryRouteResult& routeBefore,
                             const VehicleExecutionState& executionBefore,
                             double vehicleLoadBefore)
{
    assert(sameOrders(ordersBefore, graph.getOrdersSnapshot()));
    assert(sameDeliveryRoute(routeBefore, graph.getLastDeliveryRoute()));
    assert(sameVehicleExecution(executionBefore, graph.getVehicleExecutionState()));
    assert(nearlyEqual(vehicleLoadBefore, graph.getVehicleCurrentLoad()));
}

void assertRouteCleared(const DeliveryRouteResult& route)
{
    assert(!route.reachable);
    assert(route.path.empty());
    assert(route.visitOrder.empty());
    assert(route.schedule.empty());
}

void assertVehiclePlanInvalidatedWithHistory(const VehicleExecutionState& before,
                                             const VehicleExecutionState& after)
{
    assert(!after.active);
    assert(after.currentNodeId == before.currentNodeId);
    assert(after.warehouseId == before.warehouseId);
    assert(nearlyEqual(after.currentTime, before.currentTime));
    assert(nearlyEqual(after.currentLoad, before.currentLoad));
    assert(after.deliveredOrderCount == before.deliveredOrderCount);
    assert(after.totalOrderCount == before.totalOrderCount);
    assert(after.traveledPath == before.traveledPath);
    assert(after.nextVisitIndex == 0);
    assert(after.currentPathIndex == 0);
}

DeliveryRouteResult makeCompleteGuiDeliveryRoute()
{
    DeliveryRouteResult route;
    route.reachable = true;
    route.timeWindowFeasible = true;
    route.lateOrderCount = 0;
    route.path = {1, 2, 1};
    route.visitOrder = {2};
    route.returnStartIndex = 2;

    DeliveryOrderTiming timing;
    timing.orderId = 100;
    timing.destinationId = 2;
    route.schedule.push_back(timing);
    return route;
}

void testGuiDirectQueryAllowedOnlyWhenNoDeliveryIsActive()
{
    assert(GuiState::canRunPointToPointQuery(false));
    assert(!GuiState::canRunPointToPointQuery(true));
}

void testGuiAdvanceRejectsIncompleteRoute()
{
    DeliveryRouteResult incomplete;
    incomplete.reachable = true;
    incomplete.path = {1, 2};

    assert(!GuiState::canAdvanceFullDelivery(GuiState::LastPlanMode::FULL, true, incomplete));
    assert(!GuiState::canAdvanceFullDelivery(GuiState::LastPlanMode::DIRECT, true,
                                             makeCompleteGuiDeliveryRoute()));
}

void testGuiAdvanceAcceptsCompleteFullRoute()
{
    assert(GuiState::canAdvanceFullDelivery(GuiState::LastPlanMode::FULL, true,
                                            makeCompleteGuiDeliveryRoute()));
}

void testGuiPlanModeAfterAdvance()
{
    const DeliveryRouteResult route = makeCompleteGuiDeliveryRoute();
    assert(GuiState::planModeAfterAdvance(true, route) == GuiState::LastPlanMode::FULL);
    assert(GuiState::planModeAfterAdvance(false, route) == GuiState::LastPlanMode::NONE);

    DeliveryRouteResult incomplete;
    incomplete.reachable = true;
    assert(GuiState::planModeAfterAdvance(true, incomplete) == GuiState::LastPlanMode::NONE);
}

void testGuiUrgentInsertRequiresFullActiveContext()
{
    assert(GuiState::canInsertUrgentOrder(GuiState::LastPlanMode::FULL, true, 1));
    assert(!GuiState::canInsertUrgentOrder(GuiState::LastPlanMode::DIRECT, true, 1));
    assert(!GuiState::canInsertUrgentOrder(GuiState::LastPlanMode::FULL, false, 1));
    assert(!GuiState::canInsertUrgentOrder(GuiState::LastPlanMode::FULL, true, 0));
}

void testGuiTrafficReplanStateProtection()
{
    using GuiState::LastPlanMode;
    using GuiState::TrafficReplanAction;

    assert(GuiState::trafficReplanAction(LastPlanMode::FULL, true) ==
           TrafficReplanAction::FULL);
    assert(GuiState::trafficReplanAction(LastPlanMode::DIRECT, false) ==
           TrafficReplanAction::DIRECT);
    assert(GuiState::trafficReplanAction(LastPlanMode::DIRECT, true) ==
           TrafficReplanAction::INVALID);
    assert(GuiState::trafficReplanAction(LastPlanMode::FULL, false) ==
           TrafficReplanAction::INVALID);
    assert(GuiState::trafficReplanAction(LastPlanMode::NONE, false) ==
           TrafficReplanAction::NONE);
    assert(GuiState::trafficReplanAction(LastPlanMode::NONE, true) ==
           TrafficReplanAction::INVALID);
}

void testGuiFullDeliveryRouteValidation()
{
    DeliveryRouteResult route = makeCompleteGuiDeliveryRoute();
    assert(GuiState::isCompleteFullDeliveryRoute(route));

    route.timeWindowFeasible = false;
    assert(!GuiState::isCompleteFullDeliveryRoute(route));

    route = makeCompleteGuiDeliveryRoute();
    route.returnStartIndex = static_cast<int>(route.path.size());
    assert(!GuiState::isCompleteFullDeliveryRoute(route));
}

void testDuplicateDirectedEdgeRejected()
{
    Graph graph;
    graph.addNode(1, "Warehouse", WAREHOUSE);
    graph.addNode(2, "Destination", DELIVERY_POINT);
    graph.addEdge(1, 2, 10, 5, 7);
    graph.addEdge(1, 2, 1, 1, 1);

    const Edge* edge = graph.findEdge(1, 2);
    assert(edge != nullptr);
    assert(std::abs(edge->time - 10.0) < 1e-9);
    assert(std::abs(edge->distance - 5.0) < 1e-9);
    assert(std::abs(edge->cost - 7.0) < 1e-9);

    graph.dijkstra(1, 2, ROUTE_WEIGHT_DISTANCE);
    assert(graph.getLastDeliveryRoute().reachable);
    assert(std::abs(graph.getLastDeliveryRoute().totalWeight - 5.0) < 1e-9);
}

void testReverseDirectedEdgeAllowed()
{
    Graph graph;
    graph.addNode(1, "Warehouse", WAREHOUSE);
    graph.addNode(2, "Destination", DELIVERY_POINT);
    graph.addEdge(1, 2, 10, 5, 7);
    graph.addEdge(2, 1, 20, 9, 11);

    const Edge* forward = graph.findEdge(1, 2);
    const Edge* reverse = graph.findEdge(2, 1);
    assert(forward != nullptr);
    assert(reverse != nullptr);
    assert(std::abs(forward->time - 10.0) < 1e-9);
    assert(std::abs(reverse->time - 20.0) < 1e-9);
}

void testRejectedDuplicateKeepsRouteState()
{
    Graph graph;
    graph.addNode(1, "Warehouse", WAREHOUSE);
    graph.addNode(2, "Destination", DELIVERY_POINT);
    graph.addNode(3, "Transfer", TRANSFER_STATION);
    graph.addEdge(1, 2, 10, 5, 7);
    graph.addEdge(1, 3, 20, 9, 11);
    graph.addEdge(3, 2, 5, 2, 3);

    graph.dijkstra(1, 2, ROUTE_WEIGHT_DISTANCE);
    const std::vector<int> originalPath = graph.getLastDeliveryRoute().path;
    const double originalWeight = graph.getLastDeliveryRoute().totalWeight;

    graph.addEdge(1, 2, 1, 1, 1);

    assert(graph.getLastDeliveryRoute().reachable);
    assert(graph.getLastDeliveryRoute().path == originalPath);
    assert(std::abs(graph.getLastDeliveryRoute().totalWeight - originalWeight) < 1e-9);
}

void testDeletedRoadCanBeAddedAgain()
{
    Graph graph;
    graph.addNode(1, "Warehouse", WAREHOUSE);
    graph.addNode(2, "Destination", DELIVERY_POINT);
    graph.addEdge(1, 2, 10, 5, 7);
    graph.deleteEdge(1, 2);
    assert(graph.findEdge(1, 2) == nullptr);

    graph.addEdge(1, 2, 3, 2, 4);

    const Edge* edge = graph.findEdge(1, 2);
    assert(edge != nullptr);
    assert(std::abs(edge->time - 3.0) < 1e-9);
    assert(std::abs(edge->distance - 2.0) < 1e-9);
    assert(std::abs(edge->cost - 4.0) < 1e-9);
}

void testLoadRejectsDuplicateDirectedEdge()
{
    const std::filesystem::path path =
        std::filesystem::temp_directory_path() / "ecommerce_logistics_duplicate_edge_test.txt";
    {
        std::ofstream output(path);
        output << "NODES\n"
               << "2\n"
               << "1|Warehouse|WAREHOUSE|0|0\n"
               << "2|Destination|DELIVERY_POINT|1|1\n"
               << "EDGES\n"
               << "2\n"
               << "1|2|10|5|7\n"
               << "1|2|1|1|1\n";
        assert(output.good());
    }

    Graph graph;
    const bool loaded = graph.loadFromFile(path.string());
    std::filesystem::remove(path);

    assert(!loaded);
    assert(graph.getNodeCount() == 2);
    assert(graph.findEdge(1, 2) != nullptr);
}

void testDeletePendingOrderDestinationRejected()
{
    Graph graph;
    graph.addNode(1, "Warehouse", WAREHOUSE);
    graph.addNode(2, "Destination", DELIVERY_POINT);
    graph.addNode(3, "Transfer", TRANSFER_STATION);
    graph.addEdge(1, 2, 10, 5, 7);
    graph.addEdge(2, 3, 4, 2, 3);
    graph.addEdge(3, 2, 4, 2, 3);
    graph.addOrder(100, 2, 1, 8, 20, false);

    graph.deleteNode(2);

    assert(graph.getNodeCount() == 3);
    assert(graph.getNodeById(2) != nullptr);
    assert(graph.getOrderCount() == 1);
    assert(graph.findEdge(1, 2) != nullptr);
    assert(graph.findEdge(2, 3) != nullptr);
    assert(graph.findEdge(3, 2) != nullptr);
}

void testDeleteActiveRouteDestinationPreservesState()
{
    Graph graph;
    graph.addNode(1, "Warehouse", WAREHOUSE);
    graph.addNode(2, "Destination", DELIVERY_POINT);
    graph.addEdge(1, 2, 10, 5, 7);
    graph.addEdge(2, 1, 10, 5, 7);
    graph.setDeliveryDepartureTime(8.0);
    graph.addOrder(100, 2, 1, 8, 20, false);
    graph.planFullDelivery(1, ROUTE_WEIGHT_TIME);

    const DeliveryRouteResult routeBefore = graph.getLastDeliveryRoute();
    const VehicleExecutionState stateBefore = graph.getVehicleExecutionState();
    assert(stateBefore.active);

    graph.deleteNode(2);

    assert(graph.getNodeById(2) != nullptr);
    assert(graph.getOrderCount() == 1);
    assert(graph.findEdge(1, 2) != nullptr);
    assert(graph.findEdge(2, 1) != nullptr);
    assert(sameVehicleExecution(stateBefore, graph.getVehicleExecutionState()));
    assert(sameDeliveryRoute(routeBefore, graph.getLastDeliveryRoute()));
}

void testDeleteDeliveredOrderDestinationRejected()
{
    Graph graph;
    graph.addNode(1, "Warehouse", WAREHOUSE);
    graph.addNode(2, "Destination", DELIVERY_POINT);
    graph.addEdge(1, 2, 10, 5, 7);
    graph.addEdge(2, 1, 10, 5, 7);
    graph.setDeliveryDepartureTime(8.0);
    graph.addOrder(100, 2, 1, 8, 20, false);
    graph.planFullDelivery(1, ROUTE_WEIGHT_TIME);
    graph.advanceDelivery();

    const VehicleExecutionState deliveredState = graph.getVehicleExecutionState();
    assert(!deliveredState.active);
    assert(deliveredState.deliveredOrderCount == deliveredState.totalOrderCount);

    graph.deleteNode(2);

    assert(graph.getNodeById(2) != nullptr);
    assert(graph.getOrderCount() == 1);
    assert(graph.findEdge(1, 2) != nullptr);
    assert(graph.findEdge(2, 1) != nullptr);
}

void testDeleteUnreferencedNodeSucceeds()
{
    Graph graph;
    graph.addNode(1, "Warehouse", WAREHOUSE);
    graph.addNode(2, "Destination", DELIVERY_POINT);
    graph.addNode(3, "Transfer", TRANSFER_STATION);
    graph.addEdge(1, 2, 10, 5, 7);
    graph.addEdge(2, 3, 4, 2, 3);
    graph.addEdge(3, 2, 4, 2, 3);
    graph.addOrder(100, 2, 1, 8, 20, false);

    graph.deleteNode(3);

    assert(graph.getNodeCount() == 2);
    assert(graph.getNodeById(3) == nullptr);
    assert(graph.getNodeById(2) != nullptr);
    assert(graph.getOrderCount() == 1);
    assert(graph.findEdge(1, 2) != nullptr);
    assert(graph.findEdge(2, 3) == nullptr);
    assert(graph.findEdge(3, 2) == nullptr);
}

void testDeleteNonexistentNodePreservesState()
{
    Graph graph;
    graph.addNode(1, "Warehouse", WAREHOUSE);
    graph.addNode(2, "Destination", DELIVERY_POINT);
    graph.addEdge(1, 2, 10, 5, 7);
    graph.addEdge(2, 1, 10, 5, 7);
    graph.setDeliveryDepartureTime(8.0);
    graph.addOrder(100, 2, 1, 8, 20, false);
    graph.planFullDelivery(1, ROUTE_WEIGHT_TIME);

    const DeliveryRouteResult routeBefore = graph.getLastDeliveryRoute();
    const VehicleExecutionState stateBefore = graph.getVehicleExecutionState();
    assert(stateBefore.active);

    graph.deleteNode(999);

    assert(graph.getNodeCount() == 2);
    assert(graph.getOrderCount() == 1);
    assert(graph.getNodeById(1) != nullptr);
    assert(graph.getNodeById(2) != nullptr);
    assert(graph.findEdge(1, 2) != nullptr);
    assert(graph.findEdge(2, 1) != nullptr);
    assert(sameVehicleExecution(stateBefore, graph.getVehicleExecutionState()));
    assert(sameDeliveryRoute(routeBefore, graph.getLastDeliveryRoute()));
}

void testActivePlanInvalidatedByAddNode()
{
    Graph graph;
    graph.addNode(1, "Warehouse", WAREHOUSE);
    graph.addNode(2, "Destination A", DELIVERY_POINT);
    graph.addNode(3, "Destination B", DELIVERY_POINT);
    graph.addEdge(1, 2, 1, 1, 1);
    graph.addEdge(2, 3, 1, 1, 1);
    graph.addEdge(3, 1, 1, 1, 1);
    graph.setDeliveryDepartureTime(8.0);
    graph.addOrder(100, 2, 2, 8, 20, false);
    graph.addOrder(200, 3, 3, 8, 20, false);
    graph.planFullDelivery(1, ROUTE_WEIGHT_DISTANCE);
    graph.advanceDelivery();

    const VehicleExecutionState before = graph.getVehicleExecutionState();
    assert(before.active);
    assert(before.deliveredOrderCount == 1);

    graph.addNode(99, "Unused", TRANSFER_STATION);

    assert(graph.getNodeById(99) != nullptr);
    assertVehiclePlanInvalidatedWithHistory(before, graph.getVehicleExecutionState());
    assertRouteCleared(graph.getLastDeliveryRoute());
}

void testActivePlanInvalidatedByAddEdge()
{
    Graph graph;
    graph.addNode(1, "Warehouse", WAREHOUSE);
    graph.addNode(2, "Destination", DELIVERY_POINT);
    graph.addNode(3, "Transfer", TRANSFER_STATION);
    graph.addEdge(1, 2, 10, 5, 7);
    graph.addEdge(2, 1, 10, 5, 7);
    graph.setDeliveryDepartureTime(8.0);
    graph.addOrder(100, 2, 1, 8, 20, false);
    graph.planFullDelivery(1, ROUTE_WEIGHT_DISTANCE);

    const VehicleExecutionState before = graph.getVehicleExecutionState();
    assert(before.active);
    graph.addEdge(2, 3, 3, 2, 4);

    assert(graph.findEdge(2, 3) != nullptr);
    assertVehiclePlanInvalidatedWithHistory(before, graph.getVehicleExecutionState());
    assertRouteCleared(graph.getLastDeliveryRoute());
}

void testActivePlanInvalidatedByDeletingRouteEdge()
{
    Graph graph;
    graph.addNode(1, "Warehouse", WAREHOUSE);
    graph.addNode(2, "Destination", DELIVERY_POINT);
    graph.addEdge(1, 2, 10, 5, 7);
    graph.addEdge(2, 1, 10, 5, 7);
    graph.setDeliveryDepartureTime(8.0);
    graph.addOrder(100, 2, 1, 8, 20, false);
    graph.planFullDelivery(1, ROUTE_WEIGHT_DISTANCE);

    const VehicleExecutionState before = graph.getVehicleExecutionState();
    graph.deleteEdge(1, 2);

    assert(graph.findEdge(1, 2) == nullptr);
    assertVehiclePlanInvalidatedWithHistory(before, graph.getVehicleExecutionState());
    assertRouteCleared(graph.getLastDeliveryRoute());
}

void testActivePlanInvalidatedByDeletingNonRouteEdge()
{
    Graph graph;
    graph.addNode(1, "Warehouse", WAREHOUSE);
    graph.addNode(2, "Destination", DELIVERY_POINT);
    graph.addNode(3, "Transfer", TRANSFER_STATION);
    graph.addEdge(1, 2, 10, 5, 7);
    graph.addEdge(2, 1, 10, 5, 7);
    graph.addEdge(2, 3, 4, 2, 3);
    graph.setDeliveryDepartureTime(8.0);
    graph.addOrder(100, 2, 1, 8, 20, false);
    graph.planFullDelivery(1, ROUTE_WEIGHT_DISTANCE);

    const VehicleExecutionState before = graph.getVehicleExecutionState();
    graph.deleteEdge(2, 3);

    assert(graph.findEdge(2, 3) == nullptr);
    assertVehiclePlanInvalidatedWithHistory(before, graph.getVehicleExecutionState());
    assertRouteCleared(graph.getLastDeliveryRoute());
}

void testActivePlanInvalidatedByDeletingRouteTransferNode()
{
    Graph graph;
    graph.addNode(1, "Warehouse", WAREHOUSE);
    graph.addNode(2, "Transfer", TRANSFER_STATION);
    graph.addNode(3, "Destination", DELIVERY_POINT);
    graph.addEdge(1, 2, 5, 2, 3);
    graph.addEdge(2, 3, 5, 2, 3);
    graph.addEdge(3, 1, 5, 2, 3);
    graph.setDeliveryDepartureTime(8.0);
    graph.addOrder(100, 3, 1, 8, 20, false);
    graph.planFullDelivery(1, ROUTE_WEIGHT_DISTANCE);

    const VehicleExecutionState before = graph.getVehicleExecutionState();
    graph.deleteNode(2);

    assert(graph.getNodeById(2) == nullptr);
    assertVehiclePlanInvalidatedWithHistory(before, graph.getVehicleExecutionState());
    assertRouteCleared(graph.getLastDeliveryRoute());
}

void testActivePlanInvalidatedByDeletingWarehouse()
{
    Graph graph;
    graph.addNode(1, "Warehouse", WAREHOUSE);
    graph.addNode(2, "Destination", DELIVERY_POINT);
    graph.addEdge(1, 2, 10, 5, 7);
    graph.addEdge(2, 1, 10, 5, 7);
    graph.setDeliveryDepartureTime(8.0);
    graph.addOrder(100, 2, 1, 8, 20, false);
    graph.planFullDelivery(1, ROUTE_WEIGHT_DISTANCE);

    const VehicleExecutionState before = graph.getVehicleExecutionState();
    assert(before.currentNodeId == 1);
    assert(before.warehouseId == 1);
    graph.deleteNode(1);

    assert(graph.getNodeById(1) == nullptr);
    const VehicleExecutionState after = graph.getVehicleExecutionState();
    assertVehiclePlanInvalidatedWithHistory(before, after);
    assert(after.currentNodeId == 1);
    assert(after.warehouseId == 1);
    assertRouteCleared(graph.getLastDeliveryRoute());
}

void testFailedGraphMutationsPreserveVehicleState()
{
    Graph graph;
    graph.addNode(1, "Warehouse", WAREHOUSE);
    graph.addNode(2, "Destination", DELIVERY_POINT);
    graph.addEdge(1, 2, 10, 5, 7);
    graph.addEdge(2, 1, 10, 5, 7);
    graph.setDeliveryDepartureTime(8.0);
    graph.addOrder(100, 2, 1, 8, 20, false);
    graph.planFullDelivery(1, ROUTE_WEIGHT_DISTANCE);

    const DeliveryRouteResult routeBefore = graph.getLastDeliveryRoute();
    const VehicleExecutionState stateBefore = graph.getVehicleExecutionState();

    graph.addNode(1, "Duplicate", WAREHOUSE);
    assert(sameVehicleExecution(stateBefore, graph.getVehicleExecutionState()));
    assert(sameDeliveryRoute(routeBefore, graph.getLastDeliveryRoute()));

    graph.deleteEdge(2, 3);
    assert(sameVehicleExecution(stateBefore, graph.getVehicleExecutionState()));
    assert(sameDeliveryRoute(routeBefore, graph.getLastDeliveryRoute()));

    graph.addEdge(1, 2, 1, 1, 1);
    assert(sameVehicleExecution(stateBefore, graph.getVehicleExecutionState()));
    assert(sameDeliveryRoute(routeBefore, graph.getLastDeliveryRoute()));

    graph.deleteNode(2);
    assert(sameVehicleExecution(stateBefore, graph.getVehicleExecutionState()));
    assert(sameDeliveryRoute(routeBefore, graph.getLastDeliveryRoute()));
}

void testTrafficChangeDoesNotInvalidateExecutionPlan()
{
    Graph graph;
    graph.addNode(1, "Warehouse", WAREHOUSE);
    graph.addNode(2, "Destination", DELIVERY_POINT);
    graph.addEdge(1, 2, 10, 5, 7);
    graph.addEdge(2, 1, 10, 5, 7);
    graph.setDeliveryDepartureTime(8.0);
    graph.addOrder(100, 2, 1, 8, 20, false);
    graph.planFullDelivery(1, ROUTE_WEIGHT_DISTANCE);

    const DeliveryRouteResult routeBefore = graph.getLastDeliveryRoute();
    const VehicleExecutionState stateBefore = graph.getVehicleExecutionState();
    graph.simulateTrafficChange(1.0, 0.2);

    assert(stateBefore.active);
    assert(sameVehicleExecution(stateBefore, graph.getVehicleExecutionState()));
    assert(sameDeliveryRoute(routeBefore, graph.getLastDeliveryRoute()));
}

void testAdvanceDeliveryRejectedAfterPlanInvalidation()
{
    Graph graph;
    graph.addNode(1, "Warehouse", WAREHOUSE);
    graph.addNode(2, "Destination", DELIVERY_POINT);
    graph.addEdge(1, 2, 10, 5, 7);
    graph.addEdge(2, 1, 10, 5, 7);
    graph.setDeliveryDepartureTime(8.0);
    graph.addOrder(100, 2, 1, 8, 20, false);
    graph.planFullDelivery(1, ROUTE_WEIGHT_DISTANCE);
    graph.addNode(99, "Unused", TRANSFER_STATION);

    const DeliveryRouteResult routeAfterInvalidation = graph.getLastDeliveryRoute();
    const VehicleExecutionState stateAfterInvalidation = graph.getVehicleExecutionState();
    graph.advanceDelivery();

    assert(sameVehicleExecution(stateAfterInvalidation, graph.getVehicleExecutionState()));
    assert(sameDeliveryRoute(routeAfterInvalidation, graph.getLastDeliveryRoute()));
}

void testLoadFromFileRejectedWhileExecutionActive()
{
    Graph graph;
    graph.addNode(1, "Warehouse", WAREHOUSE);
    graph.addNode(2, "Destination", DELIVERY_POINT);
    graph.addEdge(1, 2, 10, 5, 7);
    graph.addEdge(2, 1, 10, 5, 7);
    graph.setDeliveryDepartureTime(8.0);
    graph.addOrder(100, 2, 1, 8, 20, false);
    graph.planFullDelivery(1, ROUTE_WEIGHT_DISTANCE);

    const std::filesystem::path path =
        std::filesystem::temp_directory_path() / "ecommerce_logistics_active_load_test.txt";
    {
        std::ofstream output(path);
        output << "NODES\n"
               << "1\n"
               << "10|New Node|WAREHOUSE|0|0\n"
               << "EDGES\n"
               << "0\n";
        assert(output.good());
    }

    const DeliveryRouteResult routeBefore = graph.getLastDeliveryRoute();
    const VehicleExecutionState stateBefore = graph.getVehicleExecutionState();
    const int nodeCountBefore = graph.getNodeCount();
    const int orderCountBefore = graph.getOrderCount();
    const bool loaded = graph.loadFromFile(path.string());
    std::filesystem::remove(path);

    assert(!loaded);
    assert(graph.getNodeCount() == nodeCountBefore);
    assert(graph.getOrderCount() == orderCountBefore);
    assert(graph.getNodeById(10) == nullptr);
    assert(sameVehicleExecution(stateBefore, graph.getVehicleExecutionState()));
    assert(sameDeliveryRoute(routeBefore, graph.getLastDeliveryRoute()));
}

void testSuccessfulLoadClearsExistingRouteWhenInactive()
{
    Graph graph;
    graph.addNode(1, "Warehouse", WAREHOUSE);
    graph.addNode(2, "Destination", DELIVERY_POINT);
    graph.addEdge(1, 2, 10, 5, 7);
    graph.dijkstra(1, 2, ROUTE_WEIGHT_DISTANCE);
    assert(graph.getLastDeliveryRoute().reachable);

    const std::filesystem::path path =
        std::filesystem::temp_directory_path() / "ecommerce_logistics_successful_load_test.txt";
    {
        std::ofstream output(path);
        output << "NODES\n"
               << "0\n"
               << "EDGES\n"
               << "0\n";
        assert(output.good());
    }

    const int nodeCountBefore = graph.getNodeCount();
    const bool loaded = graph.loadFromFile(path.string());
    std::filesystem::remove(path);

    assert(loaded);
    assert(graph.getNodeCount() == nodeCountBefore);
    assertRouteCleared(graph.getLastDeliveryRoute());
    assert(!graph.getVehicleExecutionState().active);
}

void testUrgentInsertCapacityFailureRollsBack()
{
    Graph graph;
    graph.addNode(1, "Warehouse", WAREHOUSE);
    graph.addNode(2, "Destination", DELIVERY_POINT);
    graph.addEdge(1, 2, 10, 5, 7);
    graph.addEdge(2, 1, 10, 5, 7);
    graph.setVehicle(2.0);
    graph.setDeliveryDepartureTime(8.0);
    graph.addOrder(100, 2, 2, 8, 20, false);
    graph.planFullDelivery(1, ROUTE_WEIGHT_DISTANCE);

    const std::vector<Order> ordersBefore = graph.getOrdersSnapshot();
    const DeliveryRouteResult routeBefore = graph.getLastDeliveryRoute();
    const VehicleExecutionState executionBefore = graph.getVehicleExecutionState();
    const double vehicleLoadBefore = graph.getVehicleCurrentLoad();

    const bool inserted =
        graph.insertUrgentOrderAndReplan(200, 2, 1, 8, 20, 1, ROUTE_WEIGHT_DISTANCE);

    assert(!inserted);
    assertGraphStateMatches(graph, ordersBefore, routeBefore, executionBefore, vehicleLoadBefore);
}

void testUrgentInsertUnreachableDestinationRollsBack()
{
    Graph graph;
    graph.addNode(1, "Warehouse", WAREHOUSE);
    graph.addNode(2, "Destination", DELIVERY_POINT);
    graph.addNode(3, "Unreachable", DELIVERY_POINT);
    graph.addEdge(1, 2, 10, 5, 7);
    graph.addEdge(2, 1, 10, 5, 7);
    graph.setDeliveryDepartureTime(8.0);
    graph.addOrder(100, 2, 1, 8, 20, false);
    graph.planFullDelivery(1, ROUTE_WEIGHT_DISTANCE);

    const std::vector<Order> ordersBefore = graph.getOrdersSnapshot();
    const DeliveryRouteResult routeBefore = graph.getLastDeliveryRoute();
    const VehicleExecutionState executionBefore = graph.getVehicleExecutionState();
    const double vehicleLoadBefore = graph.getVehicleCurrentLoad();

    const bool inserted =
        graph.insertUrgentOrderAndReplan(200, 3, 1, 8, 20, 1, ROUTE_WEIGHT_DISTANCE);

    assert(!inserted);
    assertGraphStateMatches(graph, ordersBefore, routeBefore, executionBefore, vehicleLoadBefore);
}

void testUrgentInsertTimeWindowFailureRollsBack()
{
    Graph graph;
    graph.addNode(1, "Warehouse", WAREHOUSE);
    graph.addNode(2, "Destination", DELIVERY_POINT);
    graph.addEdge(1, 2, 30, 5, 7);
    graph.addEdge(2, 1, 30, 5, 7);
    graph.setDeliveryDepartureTime(8.0);
    graph.addOrder(100, 2, 1, 8, 10, false);
    graph.planFullDelivery(1, ROUTE_WEIGHT_TIME);

    const std::vector<Order> ordersBefore = graph.getOrdersSnapshot();
    const DeliveryRouteResult routeBefore = graph.getLastDeliveryRoute();
    const VehicleExecutionState executionBefore = graph.getVehicleExecutionState();
    const double vehicleLoadBefore = graph.getVehicleCurrentLoad();

    const bool inserted =
        graph.insertUrgentOrderAndReplan(200, 2, 1, 8, 8.4, 1, ROUTE_WEIGHT_TIME);

    assert(!inserted);
    assertGraphStateMatches(graph, ordersBefore, routeBefore, executionBefore, vehicleLoadBefore);
}

void testUrgentInsertInvalidInputsPreservePlan()
{
    Graph graph;
    graph.addNode(1, "Warehouse", WAREHOUSE);
    graph.addNode(2, "Destination", DELIVERY_POINT);
    graph.addEdge(1, 2, 10, 5, 7);
    graph.addEdge(2, 1, 10, 5, 7);
    graph.setDeliveryDepartureTime(8.0);
    graph.addOrder(100, 2, 1, 8, 20, false);
    graph.planFullDelivery(1, ROUTE_WEIGHT_DISTANCE);

    const std::vector<Order> ordersBefore = graph.getOrdersSnapshot();
    const DeliveryRouteResult routeBefore = graph.getLastDeliveryRoute();
    const VehicleExecutionState executionBefore = graph.getVehicleExecutionState();
    const double vehicleLoadBefore = graph.getVehicleCurrentLoad();

    assert(!graph.insertUrgentOrderAndReplan(100, 2, 1, 8, 20, 1, ROUTE_WEIGHT_DISTANCE));
    assertGraphStateMatches(graph, ordersBefore, routeBefore, executionBefore, vehicleLoadBefore);

    assert(!graph.insertUrgentOrderAndReplan(200, 999, 1, 8, 20, 1, ROUTE_WEIGHT_DISTANCE));
    assertGraphStateMatches(graph, ordersBefore, routeBefore, executionBefore, vehicleLoadBefore);

    assert(!graph.insertUrgentOrderAndReplan(200, 2, 1, 10, 9, 1, ROUTE_WEIGHT_DISTANCE));
    assertGraphStateMatches(graph, ordersBefore, routeBefore, executionBefore, vehicleLoadBefore);

    assert(!graph.insertUrgentOrderAndReplan(200, 1, 1, 8, 20, 1, ROUTE_WEIGHT_DISTANCE));
    assertGraphStateMatches(graph, ordersBefore, routeBefore, executionBefore, vehicleLoadBefore);
}

void testUrgentInsertSuccessCommitsPlan()
{
    Graph graph;
    graph.addNode(1, "Warehouse", WAREHOUSE);
    graph.addNode(2, "Destination A", DELIVERY_POINT);
    graph.addNode(3, "Destination B", DELIVERY_POINT);
    graph.addEdge(1, 2, 10, 5, 7);
    graph.addEdge(2, 3, 10, 5, 7);
    graph.addEdge(3, 1, 10, 5, 7);
    graph.setDeliveryDepartureTime(8.0);
    graph.addOrder(100, 2, 1, 8, 20, false);
    graph.planFullDelivery(1, ROUTE_WEIGHT_DISTANCE);

    const bool inserted =
        graph.insertUrgentOrderAndReplan(200, 3, 2, 8, 20, 1, ROUTE_WEIGHT_DISTANCE);

    assert(inserted);
    const std::vector<Order> orders = graph.getOrdersSnapshot();
    assert(orders.size() == 2);
    assert(orders[1].id == 200);
    assert(orders[1].destinationId == 3);
    assert(orders[1].urgent);
    assert(!orders[1].delivered);

    const DeliveryRouteResult& route = graph.getLastDeliveryRoute();
    const VehicleExecutionState& execution = graph.getVehicleExecutionState();
    assert(route.reachable);
    assert(route.timeWindowFeasible);
    assert(route.lateOrderCount == 0);
    assert(!route.path.empty());
    assert(route.path.front() == 1);
    assert(route.path.back() == 1);
    assert(route.returnStartIndex >= 0);
    assert(route.returnStartIndex < static_cast<int>(route.path.size()));
    assert(route.schedule.size() == 2);
    assert(scheduleContainsOrder(route, 100));
    assert(scheduleContainsOrder(route, 200));
    assert(execution.active);
    assert(execution.totalOrderCount == 2);
    assert(execution.nextVisitIndex == 0);
    assert(execution.currentPathIndex == 0);
    assert(nearlyEqual(execution.currentLoad, pendingOrderQuantity(orders)));
    assert(nearlyEqual(graph.getVehicleCurrentLoad(), execution.currentLoad));
}

void testUrgentInsertPartialDeliveryRollback()
{
    Graph graph;
    graph.addNode(1, "Warehouse", WAREHOUSE);
    graph.addNode(2, "Destination A", DELIVERY_POINT);
    graph.addNode(3, "Destination B", DELIVERY_POINT);
    graph.addNode(4, "Unreachable", DELIVERY_POINT);
    graph.addEdge(1, 2, 10, 5, 7);
    graph.addEdge(2, 3, 10, 5, 7);
    graph.addEdge(3, 1, 10, 5, 7);
    graph.setDeliveryDepartureTime(8.0);
    graph.addOrder(100, 2, 2, 8, 20, false);
    graph.addOrder(200, 3, 2, 8, 20, false);
    graph.planFullDelivery(1, ROUTE_WEIGHT_DISTANCE);
    graph.advanceDelivery();

    const std::vector<Order> ordersBefore = graph.getOrdersSnapshot();
    const DeliveryRouteResult routeBefore = graph.getLastDeliveryRoute();
    const VehicleExecutionState executionBefore = graph.getVehicleExecutionState();
    const double vehicleLoadBefore = graph.getVehicleCurrentLoad();
    assert(executionBefore.active);
    assert(executionBefore.deliveredOrderCount == 1);

    const bool inserted =
        graph.insertUrgentOrderAndReplan(300, 4, 1, 8, 20, 1, ROUTE_WEIGHT_DISTANCE);

    assert(!inserted);
    assertGraphStateMatches(graph, ordersBefore, routeBefore, executionBefore, vehicleLoadBefore);
}

void testUrgentRollbackRestoresBothLoadFields()
{
    Graph graph;
    graph.addNode(1, "Warehouse", WAREHOUSE);
    graph.addNode(2, "Destination A", DELIVERY_POINT);
    graph.addNode(3, "Destination B", DELIVERY_POINT);
    graph.addEdge(1, 2, 10, 5, 7);
    graph.addEdge(2, 3, 10, 5, 7);
    graph.addEdge(3, 1, 10, 5, 7);
    graph.setVehicle(4.0);
    graph.setDeliveryDepartureTime(8.0);
    graph.addOrder(100, 2, 2, 8, 20, false);
    graph.addOrder(200, 3, 2, 8, 20, false);
    graph.planFullDelivery(1, ROUTE_WEIGHT_DISTANCE);
    graph.advanceDelivery();

    const double executionLoadBefore = graph.getVehicleExecutionState().currentLoad;
    const double vehicleLoadBefore = graph.getVehicleCurrentLoad();
    assert(nearlyEqual(vehicleLoadBefore, executionLoadBefore));

    const bool inserted =
        graph.insertUrgentOrderAndReplan(300, 2, 3, 8, 20, 1, ROUTE_WEIGHT_DISTANCE);

    assert(!inserted);
    assert(nearlyEqual(graph.getVehicleExecutionState().currentLoad, executionLoadBefore));
    assert(nearlyEqual(graph.getVehicleCurrentLoad(), vehicleLoadBefore));
}

void testUrgentInsertSuccessSynchronizesLoads()
{
    Graph graph;
    graph.addNode(1, "Warehouse", WAREHOUSE);
    graph.addNode(2, "Destination", DELIVERY_POINT);
    graph.addEdge(1, 2, 10, 5, 7);
    graph.addEdge(2, 1, 10, 5, 7);
    graph.setDeliveryDepartureTime(8.0);
    graph.addOrder(100, 2, 1, 8, 20, false);
    graph.planFullDelivery(1, ROUTE_WEIGHT_DISTANCE);

    const bool inserted =
        graph.insertUrgentOrderAndReplan(200, 2, 2, 8, 20, 1, ROUTE_WEIGHT_DISTANCE);

    assert(inserted);
    const double pendingQuantity = pendingOrderQuantity(graph.getOrdersSnapshot());
    assert(nearlyEqual(graph.getVehicleExecutionState().currentLoad, pendingQuantity));
    assert(nearlyEqual(graph.getVehicleCurrentLoad(), pendingQuantity));
}

void testUrgentRollbackRepeatedAllocationsAreDestructorSafe()
{
    Graph graph;
    graph.addNode(1, "Warehouse", WAREHOUSE);
    graph.addNode(2, "Destination", DELIVERY_POINT);
    graph.addNode(3, "Unreachable", DELIVERY_POINT);
    graph.addEdge(1, 2, 10, 5, 7);
    graph.addEdge(2, 1, 10, 5, 7);
    graph.setDeliveryDepartureTime(8.0);
    graph.addOrder(100, 2, 1, 8, 20, false);
    graph.planFullDelivery(1, ROUTE_WEIGHT_DISTANCE);

    for (int i = 0; i < 20; ++i)
    {
        assert(!graph.insertUrgentOrderAndReplan(1000 + i, 3, 1, 8, 20, 1,
                                                  ROUTE_WEIGHT_DISTANCE));
        assert(graph.getOrderCount() == 1);
    }
}

void testUrgentTransactionRejectsInactiveExecution()
{
    Graph graph;
    graph.addNode(1, "Warehouse", WAREHOUSE);
    graph.addNode(2, "Destination", DELIVERY_POINT);
    graph.addEdge(1, 2, 10, 5, 7);
    graph.addOrder(100, 2, 1, 8, 20, false);

    const std::vector<Order> ordersBefore = graph.getOrdersSnapshot();
    const DeliveryRouteResult routeBefore = graph.getLastDeliveryRoute();
    const VehicleExecutionState executionBefore = graph.getVehicleExecutionState();
    const double vehicleLoadBefore = graph.getVehicleCurrentLoad();

    const bool inserted =
        graph.insertUrgentOrderAndReplan(200, 2, 1, 8, 20, 1, ROUTE_WEIGHT_DISTANCE);

    assert(!inserted);
    assertGraphStateMatches(graph, ordersBefore, routeBefore, executionBefore, vehicleLoadBefore);
}

void testFastestTimeUsesTravelTimeWeight()
{
    Graph graph;
    graph.addNode(1, "Warehouse", WAREHOUSE);
    graph.addNode(2, "Destination", DELIVERY_POINT);
    graph.addNode(3, "Transfer", TRANSFER_STATION);
    graph.addEdge(1, 2, 10, 5, 5);
    graph.addEdge(1, 3, 8, 1, 1);
    graph.addEdge(3, 2, 8, 1, 1);

    graph.dijkstra(1, 2, ROUTE_WEIGHT_DISTANCE);
    assert((graph.getLastDeliveryRoute().path == std::vector<int>{1, 3, 2}));

    graph.dijkstra(1, 2, ROUTE_WEIGHT_TIME);
    assert((graph.getLastDeliveryRoute().path == std::vector<int>{1, 2}));
    assert(std::abs(graph.getLastDeliveryRoute().totalWeight - 10.0) < 1e-9);
}

void testFullDeliveryUsesFastestTimePaths()
{
    Graph graph;
    graph.addNode(1, "Warehouse", WAREHOUSE);
    graph.addNode(2, "Destination A", DELIVERY_POINT);
    graph.addNode(3, "Destination B", DELIVERY_POINT);
    graph.addNode(4, "Fast Transfer", TRANSFER_STATION);

    graph.addEdge(1, 2, 50, 1, 1);
    graph.addEdge(2, 3, 50, 1, 1);
    graph.addEdge(3, 1, 50, 1, 1);
    graph.addEdge(1, 4, 5, 5, 5);
    graph.addEdge(4, 2, 5, 5, 5);
    graph.addEdge(2, 4, 5, 5, 5);
    graph.addEdge(4, 3, 5, 5, 5);
    graph.addEdge(3, 4, 5, 5, 5);
    graph.addEdge(4, 1, 5, 5, 5);

    graph.setDeliveryDepartureTime(8.0);
    graph.addOrder(1, 2, 1, 8, 20, false);
    graph.addOrder(2, 3, 1, 8, 20, false);

    graph.planFullDelivery(1, ROUTE_WEIGHT_TIME);
    const DeliveryRouteResult& route = graph.getLastDeliveryRoute();
    assert(route.reachable);
    assert(route.timeWindowFeasible);
    assert(containsPathNode(route.path, 4));
    assert(route.totalWeight < 100.0);
}

void testHardTimeWindowRejectsLateDelivery()
{
    Graph graph;
    graph.addNode(1, "Warehouse", WAREHOUSE);
    graph.addNode(2, "Destination", DELIVERY_POINT);
    graph.addEdge(1, 2, 60, 1, 1);
    graph.addEdge(2, 1, 60, 1, 1);

    graph.setDeliveryDepartureTime(8.0);
    graph.addOrder(1, 2, 1, 8, 8.5, true);
    graph.planFullDelivery(1, ROUTE_WEIGHT_DISTANCE);

    assert(!graph.getLastDeliveryRoute().reachable);
}

void testHardTimeWindowAcceptsOnTimeDelivery()
{
    Graph graph;
    graph.addNode(1, "Warehouse", WAREHOUSE);
    graph.addNode(2, "Destination", DELIVERY_POINT);
    graph.addEdge(1, 2, 20, 1, 1);
    graph.addEdge(2, 1, 20, 1, 1);

    graph.setDeliveryDepartureTime(8.0);
    graph.addOrder(1, 2, 1, 8, 10, false);
    graph.planFullDelivery(1, ROUTE_WEIGHT_DISTANCE);

    assert(graph.getLastDeliveryRoute().reachable);
    assert(graph.getLastDeliveryRoute().timeWindowFeasible);
}

void testTrafficSimulationKeepsRouteUntilReplan()
{
    Graph graph;
    graph.addNode(1, "Warehouse", WAREHOUSE);
    graph.addNode(2, "Destination", DELIVERY_POINT);
    graph.addEdge(1, 2, 10, 1, 1);
    graph.addEdge(2, 1, 10, 1, 1);
    graph.dijkstra(1, 2, ROUTE_WEIGHT_TIME);
    const std::vector<int> originalPath = graph.getLastDeliveryRoute().path;

    graph.simulateTrafficChange(0.10, 0.20);

    assert(graph.getLastDeliveryRoute().reachable);
    assert(graph.getLastDeliveryRoute().path == originalPath);
}

void testVehicleExecutionReplansRemainingOrders()
{
    Graph graph;
    graph.addNode(1, "Warehouse", WAREHOUSE);
    graph.addNode(2, "Destination A", DELIVERY_POINT);
    graph.addNode(3, "Destination B", DELIVERY_POINT);
    graph.addEdge(1, 2, 10, 1, 1);
    graph.addEdge(2, 1, 10, 1, 1);
    graph.addEdge(1, 3, 12, 1, 1);
    graph.addEdge(3, 1, 12, 1, 1);
    graph.addEdge(2, 3, 8, 1, 1);
    graph.addEdge(3, 2, 8, 1, 1);

    graph.setDeliveryDepartureTime(8.0);
    graph.addOrder(100, 2, 2, 8, 20, false);
    graph.addOrder(200, 3, 3, 8, 20, false);
    graph.planFullDelivery(1, ROUTE_WEIGHT_TIME);

    const VehicleExecutionState initialState = graph.getVehicleExecutionState();
    assert(initialState.active);
    assert(initialState.currentNodeId == 1);
    assert(initialState.currentLoad == 5);
    assert(initialState.deliveredOrderCount == 0);
    assert(initialState.traveledPath.size() == 1);
    assert(initialState.traveledPath.front() == 1);

    const int firstDestination = graph.getLastDeliveryRoute().visitOrder.front();
    graph.advanceDelivery();

    const VehicleExecutionState afterFirstDelivery = graph.getVehicleExecutionState();
    assert(afterFirstDelivery.active);
    assert(afterFirstDelivery.currentNodeId == firstDestination);
    assert(afterFirstDelivery.deliveredOrderCount == 1);
    assert(afterFirstDelivery.currentPathIndex > 0);
    assert(afterFirstDelivery.traveledPath.size() >= 2);
    assert(afterFirstDelivery.traveledPath.front() == 1);
    assert(afterFirstDelivery.traveledPath.back() == firstDestination);

    const int deliveredOrderId = firstDestination == 2 ? 100 : 200;
    const int remainingDestination = firstDestination == 2 ? 3 : 2;
    const int currentNodeId = afterFirstDelivery.currentNodeId;
    graph.addOrder(300, remainingDestination, 1, 8, 20, true);
    graph.replanFullDelivery(1, ROUTE_WEIGHT_TIME);

    assert(graph.getVehicleExecutionState().active);
    assert(graph.getVehicleExecutionState().deliveredOrderCount == 1);
    assert(graph.getVehicleExecutionState().currentPathIndex == 0);
    assert(graph.getVehicleExecutionState().traveledPath.back() == currentNodeId);
    assert(graph.getLastDeliveryRoute().reachable);
    assert(graph.getLastDeliveryRoute().path.front() == currentNodeId);
    assert(!scheduleContainsOrder(graph.getLastDeliveryRoute(), deliveredOrderId));
    assert(scheduleContainsOrder(graph.getLastDeliveryRoute(), 300));
}
} // namespace

int main()
{
    std::ostringstream quietOutput;
    std::streambuf* previousBuffer = std::cout.rdbuf(quietOutput.rdbuf());

    testGuiDirectQueryAllowedOnlyWhenNoDeliveryIsActive();
    testGuiAdvanceRejectsIncompleteRoute();
    testGuiAdvanceAcceptsCompleteFullRoute();
    testGuiPlanModeAfterAdvance();
    testGuiUrgentInsertRequiresFullActiveContext();
    testGuiTrafficReplanStateProtection();
    testGuiFullDeliveryRouteValidation();
    testDuplicateDirectedEdgeRejected();
    testReverseDirectedEdgeAllowed();
    testRejectedDuplicateKeepsRouteState();
    testDeletedRoadCanBeAddedAgain();
    testLoadRejectsDuplicateDirectedEdge();
    testDeletePendingOrderDestinationRejected();
    testDeleteActiveRouteDestinationPreservesState();
    testDeleteDeliveredOrderDestinationRejected();
    testDeleteUnreferencedNodeSucceeds();
    testDeleteNonexistentNodePreservesState();
    testActivePlanInvalidatedByAddNode();
    testActivePlanInvalidatedByAddEdge();
    testActivePlanInvalidatedByDeletingRouteEdge();
    testActivePlanInvalidatedByDeletingNonRouteEdge();
    testActivePlanInvalidatedByDeletingRouteTransferNode();
    testActivePlanInvalidatedByDeletingWarehouse();
    testFailedGraphMutationsPreserveVehicleState();
    testTrafficChangeDoesNotInvalidateExecutionPlan();
    testAdvanceDeliveryRejectedAfterPlanInvalidation();
    testLoadFromFileRejectedWhileExecutionActive();
    testSuccessfulLoadClearsExistingRouteWhenInactive();
    testUrgentInsertCapacityFailureRollsBack();
    testUrgentInsertUnreachableDestinationRollsBack();
    testUrgentInsertTimeWindowFailureRollsBack();
    testUrgentInsertInvalidInputsPreservePlan();
    testUrgentInsertSuccessCommitsPlan();
    testUrgentInsertPartialDeliveryRollback();
    testUrgentRollbackRestoresBothLoadFields();
    testUrgentInsertSuccessSynchronizesLoads();
    testUrgentRollbackRepeatedAllocationsAreDestructorSafe();
    testUrgentTransactionRejectsInactiveExecution();
    testFastestTimeUsesTravelTimeWeight();
    testFullDeliveryUsesFastestTimePaths();
    testHardTimeWindowRejectsLateDelivery();
    testHardTimeWindowAcceptsOnTimeDelivery();
    testTrafficSimulationKeepsRouteUntilReplan();
    testVehicleExecutionReplansRemainingOrders();

    std::cout.rdbuf(previousBuffer);
    std::cout << "graph feature tests passed" << std::endl;
    return 0;
}
