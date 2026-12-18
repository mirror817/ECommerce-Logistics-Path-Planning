#ifndef GUI_STATE_H
#define GUI_STATE_H

#include "Graph.h"

#include <algorithm>
#include <map>
#include <set>

namespace GuiState
{
enum class LastPlanMode
{
    NONE,
    DIRECT,
    FULL
};

enum class TrafficReplanAction
{
    NONE,
    DIRECT,
    FULL,
    INVALID
};

enum class OrderRouteStatus
{
    PENDING,
    ON_ROUTE,
    DELIVERED
};

inline OrderRouteStatus orderRouteStatus(const Order& order,
                                         const DeliveryRouteResult& route)
{
    if (order.delivered)
        return OrderRouteStatus::DELIVERED;

    if (route.reachable)
    {
        for (const DeliveryOrderTiming& timing : route.schedule)
        {
            if (timing.orderId == order.id && timing.destinationId == order.destinationId)
                return OrderRouteStatus::ON_ROUTE;
        }
    }

    return OrderRouteStatus::PENDING;
}

inline const char* orderRouteStatusText(const Order& order,
                                        const DeliveryRouteResult& route)
{
    switch (orderRouteStatus(order, route))
    {
    case OrderRouteStatus::DELIVERED:
        return "Delivered";
    case OrderRouteStatus::ON_ROUTE:
        return "On Route";
    case OrderRouteStatus::PENDING:
        return "Pending";
    }

    return "Pending";
}

struct RouteDifference
{
    struct StopOrderChange
    {
        int destinationId;
        int beforePosition;
        int afterPosition;
    };

    std::vector<std::pair<int, int>> commonEdges;
    std::vector<std::pair<int, int>> removedEdges;
    std::vector<std::pair<int, int>> addedEdges;
    std::vector<StopOrderChange> stopOrderChanges;
};

struct RouteRevision
{
    int version = 0;
    std::string trigger;
    bool success = true;
    double distance = 0.0;
    double cost = 0.0;
    double time = 0.0;
    DeliveryRouteResult route;
};

inline int appendRouteRevision(std::vector<RouteRevision>& history, int& nextVersion,
                               const std::string& trigger, bool success, double distance,
                               double cost, double time,
                               const DeliveryRouteResult& route)
{
    RouteRevision revision;
    revision.version = nextVersion++;
    revision.trigger = trigger;
    revision.success = success;
    revision.distance = distance;
    revision.cost = cost;
    revision.time = time;
    revision.route = route;
    history.push_back(revision);
    return revision.version;
}

inline RouteDifference buildRouteDifference(const DeliveryRouteResult& before,
                                            const DeliveryRouteResult& after)
{
    RouteDifference difference;
    if (!before.reachable || !after.reachable)
        return difference;

    using EdgeKey = std::pair<int, int>;
    std::map<EdgeKey, int> beforeCounts;
    std::map<EdgeKey, int> afterCounts;

    for (size_t i = 0; i + 1 < before.path.size(); ++i)
        ++beforeCounts[{before.path[i], before.path[i + 1]}];
    for (size_t i = 0; i + 1 < after.path.size(); ++i)
        ++afterCounts[{after.path[i], after.path[i + 1]}];

    std::map<EdgeKey, int> commonForBefore;
    std::map<EdgeKey, int> commonForAfter;
    for (const auto& entry : beforeCounts)
    {
        const auto afterIt = afterCounts.find(entry.first);
        if (afterIt == afterCounts.end())
            continue;

        const int commonCount = std::min(entry.second, afterIt->second);
        commonForBefore[entry.first] = commonCount;
        commonForAfter[entry.first] = commonCount;
    }

    for (size_t i = 0; i + 1 < before.path.size(); ++i)
    {
        const EdgeKey edge = {before.path[i], before.path[i + 1]};
        auto commonIt = commonForBefore.find(edge);
        if (commonIt != commonForBefore.end() && commonIt->second > 0)
        {
            difference.commonEdges.push_back(edge);
            --commonIt->second;
        }
        else
        {
            difference.removedEdges.push_back(edge);
        }
    }

    for (size_t i = 0; i + 1 < after.path.size(); ++i)
    {
        const EdgeKey edge = {after.path[i], after.path[i + 1]};
        auto commonIt = commonForAfter.find(edge);
        if (commonIt != commonForAfter.end() && commonIt->second > 0)
            --commonIt->second;
        else
            difference.addedEdges.push_back(edge);
    }

    std::map<int, int> beforePositions;
    std::map<int, int> afterPositions;
    for (size_t i = 0; i < before.visitOrder.size(); ++i)
        beforePositions.emplace(before.visitOrder[i], static_cast<int>(i) + 1);
    for (size_t i = 0; i < after.visitOrder.size(); ++i)
        afterPositions.emplace(after.visitOrder[i], static_cast<int>(i) + 1);

    for (size_t i = 0; i < after.visitOrder.size(); ++i)
    {
        const int destinationId = after.visitOrder[i];
        const auto beforeIt = beforePositions.find(destinationId);
        const int beforePosition = beforeIt == beforePositions.end() ? 0 : beforeIt->second;
        const int afterPosition = static_cast<int>(i) + 1;
        if (beforePosition != afterPosition)
        {
            difference.stopOrderChanges.push_back(
                {destinationId, beforePosition, afterPosition});
        }
    }

    for (size_t i = 0; i < before.visitOrder.size(); ++i)
    {
        const int destinationId = before.visitOrder[i];
        if (afterPositions.find(destinationId) == afterPositions.end())
        {
            difference.stopOrderChanges.push_back(
                {destinationId, static_cast<int>(i) + 1, 0});
        }
    }

    return difference;
}

inline DeliveryRouteResult remainingRouteForComparison(
    const DeliveryRouteResult& route, const VehicleExecutionState& execution)
{
    if (!route.reachable || !execution.active || route.path.empty())
        return route;

    const int lastPathIndex = static_cast<int>(route.path.size()) - 1;
    int pathStart = std::clamp(execution.currentPathIndex, 0, lastPathIndex);
    bool currentNodeFound = route.path[static_cast<size_t>(pathStart)] ==
                            execution.currentNodeId;
    if (!currentNodeFound)
    {
        currentNodeFound = false;
        for (int i = pathStart; i <= lastPathIndex; ++i)
        {
            if (route.path[static_cast<size_t>(i)] == execution.currentNodeId)
            {
                pathStart = i;
                currentNodeFound = true;
                break;
            }
        }
    }

    if (!currentNodeFound || pathStart == 0)
        return route;

    DeliveryRouteResult remaining = route;
    remaining.path.assign(route.path.begin() + pathStart, route.path.end());

    const int visitStart = std::clamp(
        execution.nextVisitIndex, 0, static_cast<int>(route.visitOrder.size()));
    remaining.visitOrder.assign(route.visitOrder.begin() + visitStart,
                                route.visitOrder.end());

    std::set<int> remainingDestinations(remaining.visitOrder.begin(),
                                        remaining.visitOrder.end());
    remaining.schedule.clear();
    for (const DeliveryOrderTiming& timing : route.schedule)
    {
        if (remainingDestinations.find(timing.destinationId) != remainingDestinations.end())
            remaining.schedule.push_back(timing);
    }

    remaining.returnStartIndex =
        route.returnStartIndex >= pathStart ? route.returnStartIndex - pathStart : 0;
    remaining.departureTime = execution.currentTime;
    return remaining;
}

inline bool isCompleteFullDeliveryRoute(const DeliveryRouteResult& route)
{
    return route.reachable && route.timeWindowFeasible && route.lateOrderCount == 0 &&
           !route.path.empty() && !route.visitOrder.empty() && !route.schedule.empty() &&
           route.returnStartIndex >= 0 &&
           route.returnStartIndex < static_cast<int>(route.path.size());
}

inline bool canRunPointToPointQuery(bool vehicleActive)
{
    return !vehicleActive;
}

inline bool canAdvanceFullDelivery(LastPlanMode mode, bool vehicleActive,
                                   const DeliveryRouteResult& route)
{
    return mode == LastPlanMode::FULL && vehicleActive &&
           isCompleteFullDeliveryRoute(route);
}

inline LastPlanMode planModeAfterAdvance(bool vehicleActive, const DeliveryRouteResult& route)
{
    return vehicleActive && isCompleteFullDeliveryRoute(route) ? LastPlanMode::FULL
                                                               : LastPlanMode::NONE;
}

inline bool canInsertUrgentOrder(LastPlanMode mode, bool vehicleActive, int warehouseId)
{
    return mode == LastPlanMode::FULL && vehicleActive && warehouseId > 0;
}

inline TrafficReplanAction trafficReplanAction(LastPlanMode mode, bool vehicleActive)
{
    if (mode == LastPlanMode::NONE)
        return vehicleActive ? TrafficReplanAction::INVALID : TrafficReplanAction::NONE;

    if (mode == LastPlanMode::DIRECT)
        return vehicleActive ? TrafficReplanAction::INVALID : TrafficReplanAction::DIRECT;

    if (mode == LastPlanMode::FULL)
        return vehicleActive ? TrafficReplanAction::FULL : TrafficReplanAction::INVALID;

    return TrafficReplanAction::INVALID;
}
} // namespace GuiState

#endif
