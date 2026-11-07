#include "Graph.h"
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>

using namespace std;

Graph::Graph(int maxSize) : vehicle(1, 100)
{
    capacity = maxSize;
    nodeCount = 0;
    nodes = new Node*[capacity];

    for (int i = 0; i < capacity; i++)
    {
        nodes[i] = nullptr;
    }

    orderCapacity = 100;
    orderCount = 0;
    orders = new Order*[orderCapacity];

    for (int i = 0; i < orderCapacity; i++)
    {
        orders[i] = nullptr;
    }
}

Graph::~Graph()
{
    for (int i = 0; i < nodeCount; i++)
    {
        Edge* current = nodes[i]->firstEdge;

        while (current != nullptr)
        {
            Edge* temp = current;
            current = current->next;
            delete temp;
        }

        delete nodes[i];
    }

    delete[] nodes;

    for (int i = 0; i < orderCount; i++)
    {
        delete orders[i];
    }

    delete[] orders;
}

void Graph::addNode(int id, string name, NodeType type, double x, double y) // 添加节点
{
    if (nodeCount >= capacity)
    {
        cout << "Graph is full!" << endl;
        return;
    }

    for (int i = 0; i < nodeCount; i++) // 检查节点编号是否已存在
    {
        if (nodes[i]->id == id)
        {
            cout << "Node ID already exists!" << endl;
            return;
        }
    }

    nodes[nodeCount] = new Node(id, name, type, x, y); // 创建新节点
    nodeCount++;
    cout << "Node added successfully!" << endl;
}

void Graph::displayNodes() // 显示所有节点
{
    for (int i = 0; i < nodeCount; i++)
    {
        cout << "ID: " << nodes[i]->id << ", Name: " << nodes[i]->name << endl;

        // 显示与该节点相连的边
        Edge* current = nodes[i]->firstEdge;
        while (current != nullptr)
        {
            cout << "  -> To: " << current->to << ", Distance: " << current->distance
                 << ", Time: " << current->time << ", Cost: " << current->cost << endl;
            current = current->next;
        }
    }
}

void Graph::displayMatrix()
{
    cout << "    ";
    for (int i = 0; i < nodeCount; i++)
    {
        cout << nodes[i]->id << " ";
    }
    cout << endl;

    for (int i = 0; i < nodeCount; i++)
    {
        cout << nodes[i]->id << " ";

        for (int j = 0; j < nodeCount; j++)
        {
            bool connected = false;

            Edge* current = nodes[i]->firstEdge;
            while (current != nullptr)
            {
                if (current->to == nodes[j]->id)
                {
                    connected = true;
                    break;
                }
                current = current->next;
            }

            cout << (connected ? 1 : 0) << " ";
        }

        cout << endl;
    }
}
void Graph::addEdge(int from, int to, double time, double distance, double cost)
{
    Node* fromNode = nullptr; // 起点节点

    // 找到起点节点
    for (int i = 0; i < nodeCount; i++)
    {
        if (nodes[i]->id == from)
        {
            fromNode = nodes[i];
            break;
        }
    }

    // 起点不存在
    if (fromNode == nullptr)
    {
        cout << "From node does not exist!" << endl;
        return;
    }

    Node* toNode = nullptr; // 终点节点

    for (int i = 0; i < nodeCount; i++)
    {
        if (nodes[i]->id == to)
        {
            toNode = nodes[i];
            break;
        }
    }

    // 终点不存在
    if (toNode == nullptr)
    {
        cout << "To node does not exist!" << endl;
        return;
    }

    // 创建新的边
    Edge* newEdge = new Edge(from, to, time, distance, cost);

    // 插入邻接表头部
    newEdge->next = fromNode->firstEdge; // 新边指向当前节点的第一个边
    fromNode->firstEdge = newEdge;       // 第一个边指向新边
    cout << "Edge from " << from << " to " << to << " added successfully!" << endl;
}

void Graph::deleteEdge(int from, int to)
{
    Node* fromNode = nullptr; // 起点节点

    // 找到起点节点
    for (int i = 0; i < nodeCount; i++)
    {
        if (nodes[i]->id == from)
        {
            fromNode = nodes[i];
            break;
        }
    }

    // 起点不存在
    if (fromNode == nullptr)
    {
        cout << "From node does not exist!" << endl;
        return;
    }

    Edge* current = fromNode->firstEdge;
    Edge* prev = nullptr;

    while (current != nullptr)
    {
        if (current->to == to) // 找到要删除的边
        {
            if (prev == nullptr) // 删除的是第一个边
            {
                fromNode->firstEdge = current->next;
            }
            else
            {
                prev->next = current->next;
            }
            delete current; // 释放内存
            cout << "Edge from " << from << " to " << to << " deleted." << endl;
            return;
        }
        prev = current;
        current = current->next;
    }

    cout << "Edge from " << from << " to " << to << " does not exist!" << endl;
}

void Graph::deleteNode(int id)
{
    int index = -1;

    // 查找要删除的节点
    for (int i = 0; i < nodeCount; i++)
    {
        if (nodes[i]->id == id)
        {
            index = i;
            break;
        }
    }

    // 节点不存在
    if (index == -1)
    {
        cout << "Node does not exist!" << endl;
        return;
    }
    // 删除其他节点中指向该节点的边
    for (int i = 0; i < nodeCount; i++)
    {
        if (i == index)
        {
            continue;
        }

        Edge* current = nodes[i]->firstEdge;
        Edge* previous = nullptr;

        while (current != nullptr)
        {
            if (current->to == id)
            {
                Edge* temp = current;

                if (previous == nullptr)
                {
                    nodes[i]->firstEdge = current->next;
                }
                else
                {
                    previous->next = current->next;
                }

                current = current->next;
                delete temp;
            }
            else
            {
                previous = current;
                current = current->next;
            }
        }
    }
    // 删除该节点自己的所有出边
    Edge* current = nodes[index]->firstEdge;

    while (current != nullptr)
    {
        Edge* temp = current;
        current = current->next;
        delete temp;
    }

    nodes[index]->firstEdge = nullptr;

    // 删除节点本身
    delete nodes[index];

    // 后面的节点依次向前移动
    for (int i = index; i < nodeCount - 1; i++)
    {
        nodes[i] = nodes[i + 1];
    }

    nodeCount--;

    nodes[nodeCount] = nullptr;

    cout << "Node deleted successfully!" << endl;
}

void Graph::dijkstra(int startId, int endId, int weightType)
{
    // 1. 检查权重类型
    if (weightType != 1 && weightType != 2)
    {
        cout << "Invalid weight type!" << endl;
        return;
    }

    // 2. 查找起点和终点在 nodes 数组中的位置
    int start = -1;
    int end = -1;

    for (int i = 0; i < nodeCount; i++)
    {
        if (nodes[i]->id == startId)
            start = i;

        if (nodes[i]->id == endId)
            end = i;
    }

    if (start == -1 || end == -1)
    {
        cout << "Start or end node does not exist!" << endl;
        return;
    }

    // 3. 初始化辅助数组
    const double INF = numeric_limits<double>::infinity();

    double* dist = new double[nodeCount];
    int* prev = new int[nodeCount];
    bool* visited = new bool[nodeCount];

    for (int i = 0; i < nodeCount; i++)
    {
        dist[i] = INF;
        prev[i] = -1;
        visited[i] = false;
    }

    dist[start] = 0;

    // 4. Dijkstra 主循环
    for (int step = 0; step < nodeCount; step++)
    {
        int u = -1;
        double minDist = INF;

        // 找到尚未确定最优距离的节点中，距离最小的一个
        for (int i = 0; i < nodeCount; i++)
        {
            if (!visited[i] && dist[i] < minDist)
            {
                minDist = dist[i];
                u = i;
            }
        }

        // 剩余节点均不可达
        if (u == -1)
            break;

        visited[u] = true;

        if (u == end)
            break;

        // 遍历 u 的所有出边
        Edge* edge = nodes[u]->firstEdge;

        while (edge != nullptr)
        {
            int v = -1;

            // 根据边的终点编号找到对应节点位置
            for (int i = 0; i < nodeCount; i++)
            {
                if (nodes[i]->id == edge->to)
                {
                    v = i;
                    break;
                }
            }

            if (v != -1 && !visited[v])
            {
                // weightType == 1：距离；weightType == 2：成本
                double weight = (weightType == 1) ? edge->distance : edge->cost;

                if (weight < 0)
                {
                    cout << "Dijkstra requires non-negative weights!" << endl;

                    delete[] dist;
                    delete[] prev;
                    delete[] visited;
                    return;
                }

                if (dist[u] + weight < dist[v])
                {
                    dist[v] = dist[u] + weight;
                    prev[v] = u;
                }
            }

            edge = edge->next;
        }
    }

    // 5. 检查终点是否可达
    if (dist[end] == INF)
    {
        cout << "No path exists from " << startId << " to " << endId << "." << endl;
    }
    else
    {
        // 6. 根据 prev 数组恢复路径
        int* path = new int[nodeCount];
        int pathLength = 0;

        for (int current = end; current != -1; current = prev[current])
        {
            path[pathLength++] = nodes[current]->id;
        }

        cout << (weightType == 1 ? "Shortest distance path: " : "Lowest cost path: ");

        for (int i = pathLength - 1; i >= 0; i--)
        {
            cout << path[i];

            if (i > 0)
                cout << " -> ";
        }

        cout << endl;
        cout << "Total " << (weightType == 1 ? "distance: " : "cost: ") << dist[end] << endl;

        delete[] path;
    }

    // 7. 释放辅助数组
    delete[] dist;
    delete[] prev;
    delete[] visited;
}

bool Graph::loadFromFile(const string& filename)
{
    ifstream fin(filename);

    if (!fin.is_open())
    {
        cout << "Failed to open file: " << filename << endl;
        return false;
    }

    string section;
    int count;

    // 1. 读取节点部分
    if (!(fin >> section >> count) || section != "NODES" || count < 0)
    {
        cout << "Invalid NODES section!" << endl;
        return false;
    }

    fin.ignore(numeric_limits<streamsize>::max(), '\n');

    for (int i = 0; i < count; i++)
    {
        string line;
        if (!getline(fin, line))
        {
            cout << "Error: missing node data." << endl;
            return false;
        }

        stringstream ss(line);

        string idStr, name, typeStr, xStr, yStr;

        if (!getline(ss, idStr, '|') || !getline(ss, name, '|') || !getline(ss, typeStr, '|') ||
            !getline(ss, xStr, '|') || !getline(ss, yStr))
        {
            cout << "Error: invalid node format: " << line << endl;
            return false;
        }

        try
        {
            int id = stoi(idStr);
            double x = stod(xStr);
            double y = stod(yStr);

            NodeType type;

            if (typeStr == "WAREHOUSE")
                type = WAREHOUSE;
            else if (typeStr == "DELIVERY_POINT")
                type = DELIVERY_POINT;
            else if (typeStr == "TRANSFER_STATION")
                type = TRANSFER_STATION;
            else
            {
                cout << "Error: invalid node type: " << typeStr << endl;
                return false;
            }

            addNode(id, name, type, x, y);
        }
        catch (...)
        {
            cout << "Error: invalid node data: " << line << endl;
            return false;
        }
    }

    // 2. 读取道路部分
    if (!(fin >> section >> count))
    {
        cout << "Failed to read EDGES section!" << endl;
        return false;
    }

    if (section != "EDGES" || count < 0)
    {
        cout << "Invalid EDGES section!" << endl;
        return false;
    }

    fin.ignore(numeric_limits<streamsize>::max(), '\n');

    for (int i = 0; i < count; i++)
    {
        string line;
        if (!getline(fin, line))
        {
            cout << "Failed to read edge data!" << endl;
            return false;
        }

        stringstream ss(line);
        string fromText, toText, timeText;
        string distanceText, costText;

        if (!getline(ss, fromText, '|') || !getline(ss, toText, '|') ||
            !getline(ss, timeText, '|') || !getline(ss, distanceText, '|') ||
            !getline(ss, costText))
        {
            cout << "Invalid edge format!" << endl;
            return false;
        }

        try
        {
            int from = stoi(fromText);
            int to = stoi(toText);
            double time = stod(timeText);
            double distance = stod(distanceText);
            double cost = stod(costText);

            if (time < 0 || distance < 0 || cost < 0)
            {
                cout << "Edge weights cannot be negative!" << endl;
                return false;
            }

            addEdge(from, to, time, distance, cost);
        }
        catch (...)
        {
            cout << "Invalid edge data!" << endl;
            return false;
        }
    }

    fin.close();

    cout << "Logistics data loaded successfully!" << endl;
    return true;
}

void Graph::setVehicle(double capacity)
{
    if (capacity <= 0)
    {
        cout << "Vehicle capacity must be positive!" << endl;
        return;
    }

    vehicle.capacity = capacity;
    vehicle.currentLoad = 0;

    cout << "Vehicle capacity set to " << capacity << endl;
}

void Graph::addOrder(int id, int destinationId, double quantity, double earliestTime,
                     double latestTime, bool urgent)
{
    if (orderCount >= orderCapacity)
    {
        cout << "Order list is full!" << endl;
        return;
    }

    if (quantity <= 0 || earliestTime > latestTime)
    {
        cout << "Invalid order information!" << endl;
        return;
    }

    orders[orderCount] = new Order(id, destinationId, quantity, earliestTime, latestTime, urgent);

    orderCount++;

    cout << "Order added successfully!" << endl;
}

void Graph::displayOrders()
{
    cout << "\n===== Order List =====" << endl;

    if (orderCount == 0)
    {
        cout << "No orders." << endl;
        return;
    }

    for (int i = 0; i < orderCount; i++)
    {
        cout << "Order ID: " << orders[i]->id << ", Destination: " << orders[i]->destinationId
             << ", Quantity: " << orders[i]->quantity
             << ", Time Window: " << orders[i]->earliestTime << "-" << orders[i]->latestTime
             << ", Urgent: " << (orders[i]->urgent ? "Yes" : "No") << endl;
    }
}

void Graph::planDelivery(int warehouseId, int weightType)
{
    cout << "\n===== Delivery Planning =====" << endl;

    if (weightType != 1 && weightType != 2)
    {
        cout << "Invalid route strategy!" << endl;
        return;
    }

    if (orderCount == 0)
    {
        cout << "No orders to deliver." << endl;
        return;
    }

    if (!checkVehicleCapacity())
    {
        cout << "Delivery planning stopped due to capacity limit." << endl;
        return;
    }

    cout << "Warehouse: " << warehouseId << endl;
    cout << "Strategy: " << (weightType == 1 ? "Shortest Distance" : "Lowest Cost") << endl;

    // 第一轮：优先规划紧急订单
    for (int i = 0; i < orderCount; i++)
    {
        if (orders[i]->urgent)
        {
            cout << "\n[URGENT] Order " << orders[i]->id << " -> Destination "
                 << orders[i]->destinationId << endl;

            dijkstra(warehouseId, orders[i]->destinationId, weightType);
        }
    }

    // 第二轮：规划普通订单
    for (int i = 0; i < orderCount; i++)
    {
        if (!orders[i]->urgent)
        {
            cout << "\n[Normal] Order " << orders[i]->id << " -> Destination "
                 << orders[i]->destinationId << endl;

            dijkstra(warehouseId, orders[i]->destinationId, weightType);
        }
    }
}

bool Graph::checkVehicleCapacity()
{
    double totalQuantity = 0;

    for (int i = 0; i < orderCount; i++)
    {
        totalQuantity += orders[i]->quantity;
    }

    cout << "\n===== Vehicle Capacity Check =====" << endl;
    cout << "Total order quantity: " << totalQuantity << endl;
    cout << "Vehicle capacity: " << vehicle.capacity << endl;

    if (totalQuantity > vehicle.capacity)
    {
        cout << "Warning: Orders exceed vehicle capacity!" << endl;
        return false;
    }

    cout << "All orders can be carried by the vehicle." << endl;
    return true;
}

void Graph::planRoundTrip(int warehouseId, int destinationId, int weightType)
{
    cout << "\n===== Round Trip Planning =====" << endl;

    cout << "Outbound route:" << endl;
    dijkstra(warehouseId, destinationId, weightType);

    cout << "Return route:" << endl;
    dijkstra(destinationId, warehouseId, weightType);
}