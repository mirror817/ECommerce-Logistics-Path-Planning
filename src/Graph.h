#ifndef GRAPH_H
#define GRAPH_H
#include "Edge.h"
#include "Node.h"
#include "Order.h"
#include "Vehicle.h"
#include <string>
#include <utility>
#include <vector>

enum RouteWeightType
{
    ROUTE_WEIGHT_DISTANCE = 1,
    ROUTE_WEIGHT_COST = 2,
    ROUTE_WEIGHT_TIME = 3
};

enum DeliveryTimingStatus
{
    EARLY,
    ON_TIME,
    LATE
};

struct DeliveryOrderTiming
{
    int orderId;
    int destinationId;
    double arrivalTime;
    double serviceStartTime;
    double earliestTime;
    double latestTime;
    double waitTime;
    double penalty;
    bool urgent;
    DeliveryTimingStatus status;

    DeliveryOrderTiming()
        : orderId(0), destinationId(0), arrivalTime(0), serviceStartTime(0),
          earliestTime(0), latestTime(0), waitTime(0), penalty(0), urgent(false),
          status(ON_TIME)
    {
    }
};

struct DeliveryRouteResult
{
    bool reachable;
    bool timeWindowFeasible;
    double totalWeight;
    double totalTravelTime;
    double departureTime;
    double completionTime;
    double totalWaitTime;
    double totalPenalty;
    int lateOrderCount;
    int weightType;
    int returnStartIndex;
    std::vector<int> path;
    std::vector<int> visitOrder;
    std::vector<DeliveryOrderTiming> schedule;

    DeliveryRouteResult()
        : reachable(false), timeWindowFeasible(false), totalWeight(0), totalTravelTime(0),
          departureTime(0), completionTime(0), totalWaitTime(0), totalPenalty(0),
          lateOrderCount(0), weightType(1), returnStartIndex(-1)
    {
    }
};

struct VehicleExecutionState
{
    bool active;
    int warehouseId;
    int currentNodeId;
    double currentTime;
    double currentLoad;
    int nextVisitIndex;
    int currentPathIndex;
    int deliveredOrderCount;
    int totalOrderCount;
    std::vector<int> traveledPath;

    VehicleExecutionState()
        : active(false), warehouseId(0), currentNodeId(0), currentTime(0), currentLoad(0),
          nextVisitIndex(0), currentPathIndex(0), deliveredOrderCount(0), totalOrderCount(0)
    {
    }
};

class Graph
{
private:
    struct UrgentOrderTransactionSnapshot
    {
        int orderCount;
        std::vector<bool> deliveredStates;
        VehicleExecutionState execution;
        DeliveryRouteResult route;
        double vehicleCurrentLoad;

        UrgentOrderTransactionSnapshot() : orderCount(0), vehicleCurrentLoad(0) {}
    };

    Node** nodes;  // 节点数组
    int nodeCount; // 当前节点数量
    int capacity;  // 最大容量

    Order** orders;    // 订单指针数组
    int orderCount;    // 当前订单数量
    int orderCapacity; // 订单数组容量

    Vehicle vehicle; // 配送车辆
    DeliveryRouteResult lastDeliveryRoute;
    VehicleExecutionState vehicleExecution;

    void clearLastDeliveryRoute() { lastDeliveryRoute = DeliveryRouteResult(); }
    void invalidateVehicleExecutionAfterGraphChange();
    bool isCompleteUrgentReplanValid(int startNodeId, int warehouseId, int urgentOrderId,
                                     int weightType) const;
    void rollbackUrgentOrderTransaction(UrgentOrderTransactionSnapshot snapshot) noexcept;

    // Dijkstra 计算结果：是否可达、总权重、实际路径
    struct PathResult
    {
        bool reachable;
        double totalWeight;
        double totalTime;
        std::vector<int> path;

        PathResult() : reachable(false), totalWeight(0), totalTime(0) {}
    };

    double calculatePathTime(const std::vector<int>& path) const;

    // 返回两个节点之间的最优路径，不直接打印
    PathResult findShortestPath(int startId, int endId, int weightType) const;

    void planFullDeliveryInternal(int startNodeId, int warehouseId, double startTime, int weightType);

public:
    Graph(int maxSize = 100);
    ~Graph();

    int getNodeCount() const;
    const Node* getNodeAt(int index) const;
    const Node* getNodeById(int id) const;
    const Edge* findEdge(int from, int to) const;
    int getOrderCount() const;
    std::vector<Order> getOrdersSnapshot() const;
    const DeliveryRouteResult& getLastDeliveryRoute() const;
    const VehicleExecutionState& getVehicleExecutionState() const;
    double getVehicleCurrentLoad() const;
    double getVehicleCapacity() const;
    std::string getVehicleExecutionSummary() const;

    // 节点与道路管理
    void addNode(int id, string name, NodeType type, double x = 0, double y = 0);
    void addEdge(int from, int to, double time, double distance, double cost);
    void deleteEdge(int from, int to);
    void deleteNode(int id);

    // 网络展示与路径规划
    void displayNodes();
    void displayMatrix();
    void dijkstra(int startId, int endId, int weightType);
    bool replanDirectRoute(int startId, int endId, int weightType);
    int simulateTrafficChange(double fraction = 0.1, double increaseRatio = 0.2);

    // 数据与配送业务管理
    bool loadFromFile(const string& filename);

    void setVehicle(double capacity);
    void setDeliveryDepartureTime(double departureTime);
    void addOrder(int id, int destinationId, double quantity, double earliestTime,
                  double latestTime, bool urgent);
    bool addPendingUrgentOrder(int id, int destinationId, double quantity, double earliestTime,
                               double latestTime);
    bool insertUrgentOrderAndReplan(int id, int destinationId, double quantity,
                                    double earliestTime, double latestTime, int warehouseId,
                                    int weightType);
    void displayOrders();

    // 单车辆完整配送路线：仓库出发，访问所有待配送点，最后返回仓库
    void planFullDelivery(int warehouseId, int weightType);
    bool replanFullDelivery(int warehouseId, int weightType);
    void advanceDelivery();
    void resetDeliveryExecution();

    bool checkVehicleCapacity();

};

#endif
