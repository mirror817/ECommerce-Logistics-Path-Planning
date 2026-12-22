#ifndef GRAPH_H
#define GRAPH_H

#include "Edge.h"
#include "Node.h"
#include "Order.h"
#include "Vehicle.h"
#include <string>
#include <utility>
#include <vector>

// 路径查询使用的权重类型，对应 Edge 中的三个权重字段。
enum RouteWeightType
{
    ROUTE_WEIGHT_DISTANCE = 1, // 使用 edge.distance，求最短距离
    ROUTE_WEIGHT_COST = 2,     // 使用 edge.cost，求最低成本
    ROUTE_WEIGHT_TIME = 3      // 使用 edge.time，求最快时间
};

// 订单相对时间窗的状态。
enum DeliveryTimingStatus
{
    EARLY,   // 到达早于时间窗，需要等待
    ON_TIME, // 在时间窗内到达
    LATE     // 超过时间窗，产生惩罚
};

// 单个订单在一次配送路线中的时间安排。
// 时间字段统一使用小时；道路耗时在 Edge 中使用分钟。
struct DeliveryOrderTiming
{
    int orderId;                // 订单编号
    int destinationId;          // 配送目的地节点编号
    double arrivalTime;         // 到达该配送点的时间
    double serviceStartTime;    // 等待结束后开始服务的时间
    double earliestTime;        // 订单时间窗最早时间
    double latestTime;          // 订单时间窗最晚时间
    double waitTime;            // 早到产生的等待时间
    double penalty;             // 超过最晚时间产生的惩罚时间
    bool urgent;                // 是否为紧急订单
    DeliveryTimingStatus status; // 早到、准时或迟到

    DeliveryOrderTiming()
        : orderId(0), destinationId(0), arrivalTime(0), serviceStartTime(0), earliestTime(0),
          latestTime(0), waitTime(0), penalty(0), urgent(false), status(ON_TIME)
    {
    }
};

// 一次路径查询、初始规划或重规划得到的结果。
// 界面和版本历史都直接保存这个对象。
struct DeliveryRouteResult
{
    bool reachable;              // 是否存在可达路线
    bool timeWindowFeasible;     // 是否满足全部硬时间窗
    double totalWeight;          // 按当前策略累计的总权重
    double totalTravelTime;      // 总行驶时间，单位：小时
    double departureTime;        // 出发时间，单位：小时
    double completionTime;       // 完成并返回仓库的时间，单位：小时
    double totalWaitTime;        // 总等待时间，单位：小时
    double totalPenalty;         // 总迟到惩罚，单位：小时
    int lateOrderCount;          // 迟到订单数量
    int weightType;              // RouteWeightType 的数值
    int returnStartIndex;        // 返程边在 path 中的起始下标
    std::vector<int> path;       // 完整节点路径，例如 1 -> 3 -> 6 -> ... -> 1
    std::vector<int> visitOrder; // 配送点访问顺序
    std::vector<DeliveryOrderTiming> schedule; // 每个订单的时间安排

    DeliveryRouteResult()
        : reachable(false), timeWindowFeasible(false), totalWeight(0), totalTravelTime(0),
          departureTime(0), completionTime(0), totalWaitTime(0), totalPenalty(0), lateOrderCount(0),
          weightType(1), returnStartIndex(-1)
    {
    }
};

// 车辆执行一条已规划路线时的动态状态。
struct VehicleExecutionState
{
    bool active;                 // 是否正在执行配送
    int warehouseId;             // 本次配送任务的仓库编号
    int currentNodeId;           // 车辆当前所在节点
    double currentTime;          // 车辆当前时间，单位：小时
    double currentLoad;          // 车辆当前剩余载重
    int nextVisitIndex;          // 下一个待配送点在 visitOrder 中的下标
    int currentPathIndex;        // 当前节点在 path 中的下标
    int deliveredOrderCount;     // 当前计划中已经送达的订单数
    int totalOrderCount;         // 当前计划包含的订单总数，不含仅加入 Pending 的订单
    std::vector<int> traveledPath; // 已经行驶过的节点序列

    VehicleExecutionState()
        : active(false), warehouseId(0), currentNodeId(0), currentTime(0), currentLoad(0),
          nextVisitIndex(0), currentPathIndex(0), deliveredOrderCount(0), totalOrderCount(0)
    {
    }
};

// Graph 是系统的核心业务类，负责图、订单、车辆、规划结果和执行状态。
class Graph
{
private:
    // 紧急订单事务快照：用于在重规划失败时恢复操作前的完整状态。
    struct UrgentOrderTransactionSnapshot
    {
        int orderCount;                  // 操作前的订单数量
        std::vector<bool> deliveredStates; // 每个订单原来的送达状态
        VehicleExecutionState execution; // 原车辆执行状态
        DeliveryRouteResult route;       // 原路线
        double vehicleCurrentLoad;       // 原 vehicle.currentLoad

        UrgentOrderTransactionSnapshot() : orderCount(0), vehicleCurrentLoad(0) {}
    };

    Node** nodes;  // 节点指针数组，按添加顺序保存
    int nodeCount; // 当前节点数量
    int capacity;  // 节点数组最大容量

    Order** orders;    // 订单指针数组
    int orderCount;    // 当前订单数量
    int orderCapacity; // 订单数组最大容量

    Vehicle vehicle; // 当前系统使用的车辆
    DeliveryRouteResult lastDeliveryRoute;      // 最近一次查询或配送规划结果
    VehicleExecutionState vehicleExecution;     // 最近一次车辆执行状态

    void clearLastDeliveryRoute()
    {
        lastDeliveryRoute = DeliveryRouteResult();
    }

    // 图结构实际变化后，使当前规划和车辆执行失效，但尽量保留历史进度。
    void invalidateVehicleExecutionAfterGraphChange();

    // 校验紧急订单插入后生成的路线是否完整、可达、满足时间窗并覆盖所有订单。
    bool isCompleteUrgentReplanValid(int startNodeId, int warehouseId, int urgentOrderId,
                                     int weightType) const;

    // 事务失败时恢复订单数量、送达状态、车辆状态、路线和载重。
    void rollbackUrgentOrderTransaction(UrgentOrderTransactionSnapshot snapshot) noexcept;

    // 内部 Dijkstra 返回结构，不直接面向界面。
    struct PathResult
    {
        bool reachable;          // 是否找到路径
        double totalWeight;      // 按当前策略累计的权重
        double totalTime;        // 实际道路耗时，单位：分钟
        std::vector<int> path;   // 节点路径

        PathResult() : reachable(false), totalWeight(0), totalTime(0) {}
    };

    // 计算任意节点路径按当前 edge.time 累加的总分钟数。
    double calculatePathTime(const std::vector<int>& path) const;

    // 真正的 Dijkstra 核心：只计算并返回结果，不向控制台打印，也不修改成员状态。
    PathResult findShortestPath(int startId, int endId, int weightType) const;

    // 全量配送的统一内部实现。
    // startNodeId 可以是仓库，也可以是车辆中途重规划的当前位置。
    void planFullDeliveryInternal(int startNodeId, int warehouseId, double startTime,
                                  int weightType);

public:
    // 创建空图，默认最多保存 100 个节点。
    Graph(int maxSize = 100);
    // 释放所有节点、边和订单的堆内存。
    ~Graph();

    // ---------- 只读查询接口 ----------
    int getNodeCount() const;
    const Node* getNodeAt(int index) const;
    const Node* getNodeById(int id) const;
    const Edge* findEdge(int from, int to) const;
    int getOrderCount() const;
    // 返回订单副本，界面可以排序或筛选，不会改变 Graph 内部数组。
    std::vector<Order> getOrdersSnapshot() const;
    const DeliveryRouteResult& getLastDeliveryRoute() const;
    const VehicleExecutionState& getVehicleExecutionState() const;
    double getVehicleCurrentLoad() const;
    double getVehicleCapacity() const;
    // 生成车辆执行状态的可读文本。
    std::string getVehicleExecutionSummary() const;

    // ---------- 节点与道路管理 ----------
    void addNode(int id, string name, NodeType type, double x = 0, double y = 0);
    // 添加有向道路，权重依次为：耗时、距离、费用。
    void addEdge(int from, int to, double time, double distance, double cost);
    void deleteEdge(int from, int to);
    // 删除节点及其关联道路；节点仍被订单引用时拒绝删除。
    void deleteNode(int id);

    // ---------- 网络展示与路径查询 ----------
    void displayNodes();
    void displayMatrix();
    // 点对点查询入口：计算、打印，并把结果写入 lastDeliveryRoute。
    void dijkstra(int startId, int endId, int weightType);
    // 事务式点对点重规划：失败时恢复原路线并返回 false。
    bool replanDirectRoute(int startId, int endId, int weightType);
    // 随机模拟交通变化，返回发生变化的有向道路数量。
    int simulateTrafficChange(double fraction = 0.1, double increaseRatio = 0.2);

    // ---------- 数据与车辆/订单管理 ----------
    // 从文本配置加载节点、道路、车辆和订单。
    bool loadFromFile(const string& filename);

    void setVehicle(double capacity);
    void setDeliveryDepartureTime(double departureTime);
    // 通用新增订单接口，不执行事务式重规划。
    void addOrder(int id, int destinationId, double quantity, double earliestTime,
                  double latestTime, bool urgent);
    // 只把紧急订单加入待配送列表，保留当前路线，不改变当前计划载重。
    bool addPendingUrgentOrder(int id, int destinationId, double quantity, double earliestTime,
                               double latestTime);
    // 事务式插入紧急订单并重规划当前路线；任何一步失败都会回滚。
    bool insertUrgentOrderAndReplan(int id, int destinationId, double quantity, double earliestTime,
                                    double latestTime, int warehouseId, int weightType);
    void displayOrders();

    // ---------- 全量配送与车辆执行 ----------
    // 从指定仓库开始一次全新的单车辆全量配送规划。
    void planFullDelivery(int warehouseId, int weightType);
    // 车辆执行中时，从当前节点和当前时间重规划剩余订单；失败保留原路线。
    bool replanFullDelivery(int warehouseId, int weightType);
    // 将车辆向前推进一个配送点，更新订单送达、载重、时间和已行驶路径。
    void advanceDelivery();
    // 清空路线和车辆执行状态，并把全部订单重置为未送达。
    void resetDeliveryExecution();

    // 检查全部待配送订单数量是否超过车辆容量。
    bool checkVehicleCapacity();
};

#endif
