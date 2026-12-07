
#include "Graph.h"
#include <iostream>

using namespace std;

int main()
{
    Graph graph;

    // 从配置文件加载物流网络
    if (!graph.loadFromFile("data/logistics.txt"))
    {
        cout << "Failed to load logistics data." << endl;
        return 1;
    }

    // 显示读取到的物流网络
    cout << "\n===== Logistics Network =====" << endl;
    graph.displayNodes();
    graph.displayMatrix();

    // 测试最短距离路径
    cout << "\n===== Shortest Distance =====" << endl;
    graph.dijkstra(1, 6, 1);

    // 测试最低成本路径
    cout << "\n===== Lowest Cost =====" << endl;
    graph.dijkstra(1, 6, 2);

    cout << "\n===== Vehicle Test =====" << endl;
    Vehicle testVehicle(1, 100);

    testVehicle.load(20);
    testVehicle.load(30);
    testVehicle.load(10);

    cout << "Can carry another 50? " << (testVehicle.canCarry(50) ? "Yes" : "No") << endl;

    testVehicle.load(50);

    cout << "\n===== Configured Orders =====" << endl;
    graph.displayOrders();

    cout << "\n===== Full Delivery Planning =====" << endl;
    graph.planFullDelivery(1, 1);

    return 0;
}
