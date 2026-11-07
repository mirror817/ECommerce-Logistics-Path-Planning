#ifndef GRAPH_H
#define GRAPH_H

#include "Edge.h"
#include "Node.h"
#include "Order.h"
#include "Vehicle.h"

class Graph
{
private:
    Node** nodes;  // 节点数组
    int nodeCount; // 当前节点数量
    int capacity;  // 最大容量

    Order** orders;    // 订单指针数组
    int orderCount;    // 当前订单数量
    int orderCapacity; // 订单数组容量

    Vehicle vehicle; // 配送车辆

public:
    Graph(int maxSize = 100);
    ~Graph();

    // 节点与道路管理
    void addNode(int id, string name, NodeType type, double x = 0, double y = 0);
    void addEdge(int from, int to, double time, double distance, double cost);
    void deleteEdge(int from, int to);
    void deleteNode(int id);

    // 网络展示与路径规划
    void displayNodes();
    void displayMatrix();
    void dijkstra(int startId, int endId, int weightType);

    // 数据与配送业务管理
    bool loadFromFile(const string& filename);

    void setVehicle(double capacity);
    void addOrder(int id, int destinationId, double quantity, double earliestTime,
                  double latestTime, bool urgent);
    void displayOrders();

    void planDelivery(int warehouseId, int weightType);

    bool checkVehicleCapacity();

    void planRoundTrip(int warehouseId, int destinationId, int weightType);
};

#endif