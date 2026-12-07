#include "Graph.h"
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>

#include <algorithm>
#include <random>
#include <vector>
using namespace std;

namespace
{
constexpr double MINUTES_PER_HOUR = 60.0;

string formatClockTime(double hours)
{
    if (!isfinite(hours))
        return "--:--";

    const long long totalMinutes =
        static_cast<long long>(llround(max(0.0, hours) * MINUTES_PER_HOUR));
    ostringstream formatted;
    formatted << setfill('0') << setw(2) << totalMinutes / 60 << ':' << setw(2)
              << totalMinutes % 60;
    return formatted.str();
}

bool isValidRouteWeightType(int weightType)
{
    return weightType == ROUTE_WEIGHT_DISTANCE || weightType == ROUTE_WEIGHT_COST ||
           weightType == ROUTE_WEIGHT_TIME;
}

bool nearlyEqualDouble(double left, double right)
{
    return abs(left - right) < 1e-9;
}

double routeWeight(const Edge* edge, int weightType)
{
    if (weightType == ROUTE_WEIGHT_DISTANCE)
        return edge->distance;

    if (weightType == ROUTE_WEIGHT_COST)
        return edge->cost;

    return edge->time;
}

const char* routeStrategyName(int weightType)
{
    if (weightType == ROUTE_WEIGHT_DISTANCE)
        return "Shortest Distance";

    if (weightType == ROUTE_WEIGHT_COST)
        return "Lowest Cost";

    return "Fastest Time";
}

const char* routeMetricName(int weightType)
{
    if (weightType == ROUTE_WEIGHT_DISTANCE)
        return "distance";

    if (weightType == ROUTE_WEIGHT_COST)
        return "cost";

    return "travel time";
}

const char* routeMetricUnit(int weightType)
{
    return weightType == ROUTE_WEIGHT_TIME ? " minutes" : "";
}

const char* timingStatusText(DeliveryTimingStatus status)
{
    switch (status)
    {
    case EARLY:
        return "EARLY";
    case ON_TIME:
        return "ON_TIME";
    case LATE:
        return "LATE";
    }

    return "UNKNOWN";
}
} // namespace

Graph::Graph(int maxSize) : vehicle(1, 100, 8.0)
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

void Graph::invalidateVehicleExecutionAfterGraphChange()
{
    vehicleExecution.active = false;
    vehicleExecution.nextVisitIndex = 0;
    vehicleExecution.currentPathIndex = 0;
    clearLastDeliveryRoute();
}

int Graph::getNodeCount() const
{
    return nodeCount;
}

const Node* Graph::getNodeAt(int index) const
{
    if (index < 0 || index >= nodeCount)
        return nullptr;

    return nodes[index];
}

const Node* Graph::getNodeById(int id) const
{
    for (int i = 0; i < nodeCount; i++)
    {
        if (nodes[i]->id == id)
            return nodes[i];
    }

    return nullptr;
}

const Edge* Graph::findEdge(int from, int to) const
{
    const Node* fromNode = getNodeById(from);
    if (!fromNode)
        return nullptr;

    for (const Edge* edge = fromNode->firstEdge; edge; edge = edge->next)
    {
        if (edge->to == to)
            return edge;
    }

    return nullptr;
}

int Graph::getOrderCount() const
{
    return orderCount;
}

vector<Order> Graph::getOrdersSnapshot() const
{
    vector<Order> snapshot;
    snapshot.reserve(static_cast<size_t>(orderCount));
    for (int i = 0; i < orderCount; ++i)
        snapshot.push_back(*orders[i]);
    return snapshot;
}

const DeliveryRouteResult& Graph::getLastDeliveryRoute() const
{
    return lastDeliveryRoute;
}

const VehicleExecutionState& Graph::getVehicleExecutionState() const
{
    return vehicleExecution;
}

double Graph::getVehicleCurrentLoad() const
{
    return vehicle.currentLoad;
}

double Graph::getVehicleCapacity() const
{
    return vehicle.capacity;
}

string Graph::getVehicleExecutionSummary() const
{
    ostringstream summary;
    summary << fixed << setprecision(2);
    summary << "Vehicle execution: ";

    if (!vehicleExecution.active)
    {
        if (vehicleExecution.totalOrderCount > 0 &&
            vehicleExecution.deliveredOrderCount == vehicleExecution.totalOrderCount)
        {
            summary << "completed | returned to warehouse " << vehicleExecution.warehouseId
                    << " at " << formatClockTime(vehicleExecution.currentTime) << " | delivered "
                    << vehicleExecution.deliveredOrderCount << "/"
                    << vehicleExecution.totalOrderCount << " orders";
        }
        else
        {
            summary << "inactive";
        }
        return summary.str();
    }

    summary << "node " << vehicleExecution.currentNodeId << " | current time "
            << formatClockTime(vehicleExecution.currentTime) << " | load "
            << vehicleExecution.currentLoad << "/" << vehicle.capacity << " | delivered "
            << vehicleExecution.deliveredOrderCount << "/" << vehicleExecution.totalOrderCount
            << " orders | remaining "
            << vehicleExecution.totalOrderCount - vehicleExecution.deliveredOrderCount << " orders";
    return summary.str();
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
    invalidateVehicleExecutionAfterGraphChange();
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

    for (Edge* edge = fromNode->firstEdge; edge != nullptr; edge = edge->next)
    {
        if (edge->to == to)
        {
            cout << "Edge from " << from << " to " << to << " already exists!" << endl;
            return;
        }
    }

    // 创建新的边
    Edge* newEdge = new Edge(from, to, time, distance, cost);

    // 插入邻接表头部
    newEdge->next = fromNode->firstEdge; // 新边指向当前节点的第一个边
    fromNode->firstEdge = newEdge;       // 第一个边指向新边
    invalidateVehicleExecutionAfterGraphChange();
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
            invalidateVehicleExecutionAfterGraphChange();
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

    int referencedOrderCount = 0;
    for (int i = 0; i < orderCount; ++i)
    {
        if (orders[i]->destinationId == id)
            ++referencedOrderCount;
    }

    if (referencedOrderCount > 0)
    {
        cout << "Node deletion blocked: node " << id << " is referenced by "
             << referencedOrderCount << " order(s)." << endl;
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
    invalidateVehicleExecutionAfterGraphChange();

    cout << "Node deleted successfully!" << endl;
}

double Graph::calculatePathTime(const vector<int>& path) const
{
    double totalTime = 0.0;

    for (size_t i = 0; i + 1 < path.size(); i++)
    {
        const Node* from = getNodeById(path[i]);
        if (!from)
            return numeric_limits<double>::infinity();

        bool found = false;
        for (const Edge* edge = from->firstEdge; edge; edge = edge->next)
        {
            if (edge->to == path[i + 1])
            {
                totalTime += edge->time;
                found = true;
                break;
            }
        }

        if (!found)
            return numeric_limits<double>::infinity();
    }

    return totalTime;
}

Graph::PathResult Graph::findShortestPath(int startId, int endId, int weightType) const
{
    PathResult result;

    if (!isValidRouteWeightType(weightType))
        return result;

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
        return result;

    const double INF = numeric_limits<double>::infinity();

    vector<double> dist(nodeCount, INF);
    vector<int> prev(nodeCount, -1);
    vector<bool> visited(nodeCount, false);

    dist[start] = 0;

    // Dijkstra
    for (int step = 0; step < nodeCount; step++)
    {
        int u = -1;
        double minDist = INF;

        for (int i = 0; i < nodeCount; i++)
        {
            if (!visited[i] && dist[i] < minDist)
            {
                minDist = dist[i];
                u = i;
            }
        }

        if (u == -1)
            break;

        visited[u] = true;

        if (u == end)
            break;

        Edge* edge = nodes[u]->firstEdge;

        while (edge != nullptr)
        {
            int v = -1;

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
                double weight = routeWeight(edge, weightType);

                if (weight < 0)
                    return result;

                if (dist[u] + weight < dist[v])
                {
                    dist[v] = dist[u] + weight;
                    prev[v] = u;
                }
            }

            edge = edge->next;
        }
    }

    if (dist[end] == INF)
        return result;

    // 恢复路径
    vector<int> reversePath;

    for (int current = end; current != -1; current = prev[current])
    {
        reversePath.push_back(nodes[current]->id);
    }

    result.path.assign(reversePath.rbegin(), reversePath.rend());
    result.totalWeight = dist[end];
    result.totalTime = calculatePathTime(result.path);
    result.reachable = true;

    return result;
}

void Graph::dijkstra(int startId, int endId, int weightType)
{
    clearLastDeliveryRoute();
    // 1. 检查权重类型
    if (!isValidRouteWeightType(weightType))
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
                double weight = routeWeight(edge, weightType);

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

        cout << routeStrategyName(weightType) << " path: ";

        for (int i = pathLength - 1; i >= 0; i--)
        {
            cout << path[i];
            lastDeliveryRoute.path.push_back(path[i]);

            if (i > 0)
                cout << " -> ";
        }

        cout << endl;
        cout << "Total " << routeMetricName(weightType) << ": " << dist[end]
             << routeMetricUnit(weightType) << endl;

        lastDeliveryRoute.reachable = true;
        lastDeliveryRoute.totalWeight = dist[end];
        lastDeliveryRoute.totalTravelTime = calculatePathTime(lastDeliveryRoute.path) / 60.0;
        lastDeliveryRoute.completionTime = lastDeliveryRoute.totalTravelTime;
        lastDeliveryRoute.weightType = weightType;

        delete[] path;
    }

    // 7. 释放辅助数组
    delete[] dist;
    delete[] prev;
    delete[] visited;
}

int Graph::simulateTrafficChange(double fraction, double increaseRatio)
{
    if (fraction <= 0.0 || increaseRatio < 0.0)
        return 0;

    vector<Edge*> roads;
    for (int i = 0; i < nodeCount; ++i)
    {
        for (Edge* edge = nodes[i]->firstEdge; edge; edge = edge->next)
        {
            edge->time = edge->baseTime;
            edge->trafficStatus = TRAFFIC_CLEAR;
            roads.push_back(edge);
        }
    }

    if (roads.empty())
        return 0;

    int changedCount = max(1, static_cast<int>(roads.size() * fraction + 0.5));
    changedCount = min(changedCount, static_cast<int>(roads.size()));

    random_device seed;
    mt19937 generator(seed());
    shuffle(roads.begin(), roads.end(), generator);

    for (int i = 0; i < changedCount; ++i)
    {
        roads[i]->trafficStatus = TRAFFIC_CONGESTED;
        roads[i]->time = roads[i]->baseTime * (1.0 + increaseRatio);
    }

    return changedCount;
}

bool Graph::loadFromFile(const string& filename)
{
    if (vehicleExecution.active)
    {
        cout << "Cannot load logistics data while vehicle execution is active." << endl;
        return false;
    }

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

            if (findEdge(from, to))
            {
                cout << "Error: duplicate directed edge " << from << " -> " << to
                     << " in file." << endl;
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

    // Optional VEHICLE and ORDERS sections.
    string extraSection;

    while (fin >> extraSection)
    {
        if (extraSection == "VEHICLE")
        {
            fin.ignore(numeric_limits<streamsize>::max(), '\n');

            string line;
            if (!getline(fin, line))
            {
                cout << "Error: missing vehicle data." << endl;
                return false;
            }

            stringstream ss(line);
            string vehicleIdText, capacityText, departureText;

            if (!getline(ss, vehicleIdText, '|') || !getline(ss, capacityText, '|'))
            {
                cout << "Error: invalid vehicle format." << endl;
                return false;
            }

            try
            {
                int vehicleId = stoi(vehicleIdText);
                double capacity = stod(capacityText);
                double departureTime = 8.0;

                if (getline(ss, departureText) && !departureText.empty())
                    departureTime = stod(departureText);

                if (vehicleId <= 0 || capacity <= 0 || departureTime < 0)
                {
                    cout
                        << "Error: vehicle values must be positive and departure time non-negative."
                        << endl;
                    return false;
                }

                vehicle.id = vehicleId;
                setVehicle(capacity);
                setDeliveryDepartureTime(departureTime);
            }
            catch (...)
            {
                cout << "Error: invalid vehicle data." << endl;
                return false;
            }
        }
        else if (extraSection == "ORDERS")
        {
            int orderSectionCount;

            if (!(fin >> orderSectionCount) || orderSectionCount < 0)
            {
                cout << "Invalid ORDERS section!" << endl;
                return false;
            }

            fin.ignore(numeric_limits<streamsize>::max(), '\n');

            for (int i = 0; i < orderSectionCount; i++)
            {
                string line;
                if (!getline(fin, line))
                {
                    cout << "Error: missing order data." << endl;
                    return false;
                }

                stringstream ss(line);
                string idText, destinationText, quantityText;
                string earliestText, latestText, urgentText;

                if (!getline(ss, idText, '|') || !getline(ss, destinationText, '|') ||
                    !getline(ss, quantityText, '|') || !getline(ss, earliestText, '|') ||
                    !getline(ss, latestText, '|') || !getline(ss, urgentText))
                {
                    cout << "Error: invalid order format: " << line << endl;
                    return false;
                }

                try
                {
                    int id = stoi(idText);
                    int destinationId = stoi(destinationText);
                    double quantity = stod(quantityText);
                    double earliestTime = stod(earliestText);
                    double latestTime = stod(latestText);
                    int urgentValue = stoi(urgentText);

                    bool destinationExists = false;
                    for (int j = 0; j < nodeCount; j++)
                    {
                        if (nodes[j]->id == destinationId && nodes[j]->type == DELIVERY_POINT)
                        {
                            destinationExists = true;
                            break;
                        }
                    }

                    if (!destinationExists || (urgentValue != 0 && urgentValue != 1))
                    {
                        cout << "Error: invalid order destination or urgent flag: " << line << endl;
                        return false;
                    }

                    int previousOrderCount = orderCount;
                    addOrder(id, destinationId, quantity, earliestTime, latestTime,
                             urgentValue == 1);

                    if (orderCount == previousOrderCount)
                        return false;
                }
                catch (...)
                {
                    cout << "Error: invalid order data: " << line << endl;
                    return false;
                }
            }
        }
        else
        {
            cout << "Error: unknown configuration section: " << extraSection << endl;
            return false;
        }
    }
    fin.close();

    invalidateVehicleExecutionAfterGraphChange();
    cout << "Logistics data loaded successfully!" << endl;
    return true;
}

void Graph::setVehicle(double capacity)
{
    clearLastDeliveryRoute();
    if (capacity <= 0)
    {
        cout << "Vehicle capacity must be positive!" << endl;
        return;
    }

    vehicle.capacity = capacity;
    vehicle.currentLoad = 0;

    cout << "Vehicle capacity set to " << capacity << endl;
}

void Graph::setDeliveryDepartureTime(double departureTime)
{
    clearLastDeliveryRoute();
    if (departureTime < 0)
    {
        cout << "Vehicle departure time must be non-negative!" << endl;
        return;
    }

    vehicle.departureTime = departureTime;
}

void Graph::addOrder(int id, int destinationId, double quantity, double earliestTime,
                     double latestTime, bool urgent)
{
    if (id <= 0 || quantity <= 0 || earliestTime > latestTime)
    {
        cout << "Invalid order information!" << endl;
        return;
    }

    for (int i = 0; i < orderCount; ++i)
    {
        if (orders[i]->id == id)
        {
            cout << "Order ID already exists!" << endl;
            return;
        }
    }

    const Node* destination = getNodeById(destinationId);
    if (!destination || destination->type != DELIVERY_POINT)
    {
        cout << "Order destination must be an existing delivery point!" << endl;
        return;
    }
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

    Order* newOrder = new Order(id, destinationId, quantity, earliestTime, latestTime, urgent);

    clearLastDeliveryRoute();
    orders[orderCount] = newOrder;
    orderCount++;

    if (vehicleExecution.active)
    {
        vehicleExecution.currentLoad += quantity;
        vehicleExecution.totalOrderCount = orderCount;
    }

    cout << "Order added successfully!" << endl;
}

bool Graph::isCompleteUrgentReplanValid(int startNodeId, int warehouseId, int urgentOrderId,
                                        int weightType) const
{
    if (!vehicleExecution.active || !lastDeliveryRoute.reachable ||
        !lastDeliveryRoute.timeWindowFeasible || lastDeliveryRoute.lateOrderCount != 0 ||
        lastDeliveryRoute.weightType != weightType || lastDeliveryRoute.path.empty() ||
        lastDeliveryRoute.visitOrder.empty() || lastDeliveryRoute.schedule.empty() ||
        lastDeliveryRoute.path.front() != startNodeId ||
        lastDeliveryRoute.path.back() != warehouseId ||
        lastDeliveryRoute.returnStartIndex < 0 ||
        lastDeliveryRoute.returnStartIndex >= static_cast<int>(lastDeliveryRoute.path.size()) ||
        vehicleExecution.nextVisitIndex != 0 || vehicleExecution.currentPathIndex != 0 ||
        vehicleExecution.totalOrderCount != orderCount)
    {
        return false;
    }

    int pendingOrderCount = 0;
    int uniqueDestinationCount = 0;
    double pendingQuantity = 0.0;
    bool urgentOrderScheduled = false;

    for (int i = 0; i < orderCount; ++i)
    {
        if (orders[i]->delivered)
            continue;

        ++pendingOrderCount;
        pendingQuantity += orders[i]->quantity;

        bool firstOccurrence = true;
        for (int j = 0; j < i; ++j)
        {
            if (!orders[j]->delivered && orders[j]->destinationId == orders[i]->destinationId)
            {
                firstOccurrence = false;
                break;
            }
        }
        if (firstOccurrence)
        {
            ++uniqueDestinationCount;

            int matchingVisits = 0;
            for (int destinationId : lastDeliveryRoute.visitOrder)
            {
                if (destinationId == orders[i]->destinationId)
                    ++matchingVisits;
            }

            if (matchingVisits != 1)
                return false;
        }
    }

    if (pendingOrderCount <= 0 ||
        lastDeliveryRoute.schedule.size() != static_cast<size_t>(pendingOrderCount) ||
        !nearlyEqualDouble(vehicleExecution.currentLoad, pendingQuantity))
    {
        return false;
    }

    for (int i = 0; i < orderCount; ++i)
    {
        if (orders[i]->delivered)
            continue;

        int matchingScheduleEntries = 0;
        for (const DeliveryOrderTiming& timing : lastDeliveryRoute.schedule)
        {
            if (timing.orderId == orders[i]->id &&
                timing.destinationId == orders[i]->destinationId)
            {
                ++matchingScheduleEntries;
            }
        }

        if (matchingScheduleEntries != 1)
            return false;

        if (orders[i]->id == urgentOrderId)
            urgentOrderScheduled = true;
    }

    if (!urgentOrderScheduled)
        return false;

    for (const DeliveryOrderTiming& timing : lastDeliveryRoute.schedule)
    {
        bool belongsToPendingOrder = false;
        for (int i = 0; i < orderCount; ++i)
        {
            if (!orders[i]->delivered && orders[i]->id == timing.orderId &&
                orders[i]->destinationId == timing.destinationId)
            {
                belongsToPendingOrder = true;
                break;
            }
        }

        if (!belongsToPendingOrder)
            return false;
    }

    if (lastDeliveryRoute.visitOrder.size() != static_cast<size_t>(uniqueDestinationCount))
        return false;

    for (int destinationId : lastDeliveryRoute.visitOrder)
    {
        const Node* destination = getNodeById(destinationId);
        if (!destination || destination->type != DELIVERY_POINT)
            return false;

        int pendingOrdersAtDestination = 0;
        for (int i = 0; i < orderCount; ++i)
        {
            if (!orders[i]->delivered && orders[i]->destinationId == destinationId)
                ++pendingOrdersAtDestination;
        }

        if (pendingOrdersAtDestination == 0)
            return false;
    }

    return true;
}

void Graph::rollbackUrgentOrderTransaction(UrgentOrderTransactionSnapshot snapshot) noexcept
{
    while (orderCount > snapshot.orderCount)
    {
        --orderCount;
        delete orders[orderCount];
        orders[orderCount] = nullptr;
    }

    for (int i = 0; i < snapshot.orderCount; ++i)
        orders[i]->delivered = snapshot.deliveredStates[static_cast<size_t>(i)];

    vehicleExecution = std::move(snapshot.execution);
    lastDeliveryRoute = std::move(snapshot.route);
    vehicle.currentLoad = snapshot.vehicleCurrentLoad;
}

bool Graph::insertUrgentOrderAndReplan(int id, int destinationId, double quantity,
                                       double earliestTime, double latestTime, int warehouseId,
                                       int weightType)
{
    if (!vehicleExecution.active)
    {
        cout << "Urgent order insertion requires an active delivery plan." << endl;
        return false;
    }

    const Node* currentWarehouse = getNodeById(warehouseId);
    if (!currentWarehouse || currentWarehouse->type != WAREHOUSE ||
        warehouseId != vehicleExecution.warehouseId ||
        !getNodeById(vehicleExecution.currentNodeId))
    {
        cout << "Urgent order insertion has an invalid execution context." << endl;
        return false;
    }

    if (!isValidRouteWeightType(weightType))
    {
        cout << "Invalid route strategy!" << endl;
        return false;
    }

    if (id <= 0 || quantity <= 0 || !isfinite(quantity) || !isfinite(earliestTime) ||
        !isfinite(latestTime) || earliestTime > latestTime)
    {
        cout << "Invalid urgent order information!" << endl;
        return false;
    }

    for (int i = 0; i < orderCount; ++i)
    {
        if (orders[i]->id == id)
        {
            cout << "Order ID already exists!" << endl;
            return false;
        }
    }

    const Node* destination = getNodeById(destinationId);
    if (!destination || destination->type != DELIVERY_POINT)
    {
        cout << "Urgent order destination must be an existing delivery point!" << endl;
        return false;
    }

    if (orderCount >= orderCapacity)
    {
        cout << "Order list is full!" << endl;
        return false;
    }

    double pendingQuantity = quantity;
    for (int i = 0; i < orderCount; ++i)
    {
        if (!orders[i]->delivered)
            pendingQuantity += orders[i]->quantity;
    }

    if (pendingQuantity > vehicle.capacity)
    {
        cout << "Urgent order insertion rejected: vehicle capacity would be exceeded." << endl;
        return false;
    }

    UrgentOrderTransactionSnapshot snapshot;
    try
    {
        snapshot.orderCount = orderCount;
        snapshot.deliveredStates.reserve(static_cast<size_t>(orderCount));
        for (int i = 0; i < orderCount; ++i)
            snapshot.deliveredStates.push_back(orders[i]->delivered);
        snapshot.execution = vehicleExecution;
        snapshot.route = lastDeliveryRoute;
        snapshot.vehicleCurrentLoad = vehicle.currentLoad;
    }
    catch (const std::exception& ex)
    {
        cout << "Urgent order transaction could not create a snapshot: " << ex.what() << endl;
        return false;
    }
    catch (...)
    {
        cout << "Urgent order transaction could not create a snapshot." << endl;
        return false;
    }

    try
    {
        Order* newOrder = new Order(id, destinationId, quantity, earliestTime, latestTime, true);
        orders[orderCount] = newOrder;
        ++orderCount;

        vehicleExecution.currentLoad += quantity;
        vehicleExecution.totalOrderCount = orderCount;

        const int startNodeId = vehicleExecution.currentNodeId;
        replanFullDelivery(warehouseId, weightType);

        if (!isCompleteUrgentReplanValid(startNodeId, warehouseId, id, weightType))
        {
            rollbackUrgentOrderTransaction(std::move(snapshot));
            cout << "Urgent order insertion failed; original delivery state was restored." << endl;
            return false;
        }

        vehicle.currentLoad = vehicleExecution.currentLoad;
        cout << "Urgent order inserted and delivery route replanned successfully!" << endl;
        return true;
    }
    catch (const std::exception& ex)
    {
        rollbackUrgentOrderTransaction(std::move(snapshot));
        cout << "Urgent order insertion failed: " << ex.what()
             << ". Original delivery state was restored." << endl;
        return false;
    }
    catch (...)
    {
        rollbackUrgentOrderTransaction(std::move(snapshot));
        cout << "Urgent order insertion failed; original delivery state was restored." << endl;
        return false;
    }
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
             << ", Time Window: " << formatClockTime(orders[i]->earliestTime) << "-"
             << formatClockTime(orders[i]->latestTime)
             << ", Urgent: " << (orders[i]->urgent ? "Yes" : "No")
             << ", Delivered: " << (orders[i]->delivered ? "Yes" : "No") << endl;
    }
}

void Graph::planDelivery(int warehouseId, int weightType)
{
    cout << "\n===== Delivery Planning =====" << endl;

    if (!isValidRouteWeightType(weightType))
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
    cout << "Strategy: " << routeStrategyName(weightType) << endl;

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
        if (!orders[i]->delivered)
            totalQuantity += orders[i]->quantity;
    }

    cout << "\n===== Vehicle Capacity Check =====" << endl;
    cout << "Remaining order quantity: " << totalQuantity << endl;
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
void Graph::planFullDelivery(int warehouseId, int weightType)
{
    resetDeliveryExecution();
    planFullDeliveryInternal(warehouseId, warehouseId, vehicle.departureTime, weightType);

    if (!lastDeliveryRoute.reachable)
        return;

    vehicleExecution.active = true;
    vehicleExecution.warehouseId = warehouseId;
    vehicleExecution.currentNodeId = warehouseId;
    vehicleExecution.currentTime = vehicle.departureTime;
    vehicleExecution.currentLoad = 0;
    vehicleExecution.nextVisitIndex = 0;
    vehicleExecution.deliveredOrderCount = 0;
    vehicleExecution.totalOrderCount = orderCount;
    vehicleExecution.currentPathIndex = 0;
    vehicleExecution.traveledPath.clear();
    vehicleExecution.traveledPath.push_back(warehouseId);

    for (int i = 0; i < orderCount; ++i)
    {
        if (!orders[i]->delivered)
            vehicleExecution.currentLoad += orders[i]->quantity;
    }

    cout << getVehicleExecutionSummary() << endl;
}

void Graph::replanFullDelivery(int warehouseId, int weightType)
{
    if (!vehicleExecution.active)
    {
        planFullDelivery(warehouseId, weightType);
        return;
    }

    const int startNodeId = vehicleExecution.currentNodeId;
    const double startTime = vehicleExecution.currentTime;
    cout << "\nReplanning remaining orders from node " << startNodeId << " at time "
         << formatClockTime(startTime) << "." << endl;

    planFullDeliveryInternal(startNodeId, warehouseId, startTime, weightType);

    if (!lastDeliveryRoute.reachable)
    {
        cout << "Vehicle remains at node " << startNodeId << " at time "
             << formatClockTime(startTime) << "." << endl;
        return;
    }

    vehicleExecution.warehouseId = warehouseId;
    vehicleExecution.nextVisitIndex = 0;
    vehicleExecution.totalOrderCount = orderCount;
    vehicleExecution.currentPathIndex = 0;
    if (vehicleExecution.traveledPath.empty())
        vehicleExecution.traveledPath.push_back(startNodeId);
    vehicleExecution.currentLoad = 0;
    for (int i = 0; i < orderCount; ++i)
    {
        if (!orders[i]->delivered)
            vehicleExecution.currentLoad += orders[i]->quantity;
    }

    cout << getVehicleExecutionSummary() << endl;
}

void Graph::planFullDeliveryInternal(int startNodeId, int warehouseId, double startTime,
                                     int weightType)
{
    clearLastDeliveryRoute();
    cout << "\n========== Full Delivery Planning ==========" << endl;

    if (!isValidRouteWeightType(weightType))
    {
        cout << "Invalid route strategy!" << endl;
        return;
    }

    const Node* startNode = getNodeById(startNodeId);
    if (!startNode)
    {
        cout << "Invalid planning start node!" << endl;
        return;
    }

    bool warehouseExists = false;
    for (int i = 0; i < nodeCount; i++)
    {
        if (nodes[i]->id == warehouseId && nodes[i]->type == WAREHOUSE)
        {
            warehouseExists = true;
            break;
        }
    }

    if (!warehouseExists)
    {
        cout << "Invalid warehouse ID!" << endl;
        return;
    }

    int pendingOrderCount = 0;
    for (int i = 0; i < orderCount; ++i)
    {
        if (!orders[i]->delivered)
            ++pendingOrderCount;
    }

    if (pendingOrderCount == 0)
    {
        cout << "No remaining orders to deliver." << endl;
        return;
    }

    if (!checkVehicleCapacity())
    {
        cout << "Delivery planning stopped: vehicle capacity exceeded." << endl;
        return;
    }

    vector<int> destinations;
    vector<vector<int>> destinationOrders;

    for (int i = 0; i < orderCount; i++)
    {
        if (orders[i]->delivered)

            continue;

        int destinationId = orders[i]->destinationId;

        bool found = false;
        for (int j = 0; j < nodeCount; j++)
        {
            if (nodes[j]->id == destinationId && nodes[j]->type == DELIVERY_POINT)
            {
                found = true;
                break;
            }
        }

        if (!found)
        {
            cout << "Invalid delivery destination: " << destinationId << endl;
            return;
        }

        auto destinationIt = find(destinations.begin(), destinations.end(), destinationId);
        int destinationIndex;

        if (destinationIt == destinations.end())
        {
            destinations.push_back(destinationId);
            destinationOrders.push_back(vector<int>());
            destinationIndex = static_cast<int>(destinations.size()) - 1;
        }
        else
        {
            destinationIndex = static_cast<int>(destinationIt - destinations.begin());
        }

        destinationOrders[destinationIndex].push_back(i);
    }

    int k = static_cast<int>(destinations.size());
    if (k == 0)
    {
        cout << "No delivery destinations." << endl;
        return;
    }

    cout << "\nPlanning start node: " << startNodeId << endl;
    cout << "Return warehouse: " << warehouseId << endl;
    cout << "Strategy: " << routeStrategyName(weightType) << endl;
    cout << "Different delivery destinations: " << k << endl;
    cout << "Planning start time: " << formatClockTime(startTime) << endl;

    vector<int> keyNodes;
    keyNodes.push_back(startNodeId);
    for (int id : destinations)
        keyNodes.push_back(id);

    vector<vector<PathResult>> paths(k + 1, vector<PathResult>(k + 1));
    vector<vector<double>> pathTimes(k + 1, vector<double>(k + 1, 0.0));

    cout << "\nCalculating shortest paths between key nodes..." << endl;

    for (int i = 0; i <= k; i++)
    {
        for (int j = 0; j <= k; j++)
        {
            if (i == j)
            {
                paths[i][j].reachable = true;
                paths[i][j].totalWeight = 0;
                paths[i][j].totalTime = 0;
                paths[i][j].path.push_back(keyNodes[i]);
            }
            else
            {
                paths[i][j] = findShortestPath(keyNodes[i], keyNodes[j], weightType);
            }

            pathTimes[i][j] = paths[i][j].totalTime;
        }
    }

    for (int i = 1; i <= k; i++)
    {
        if (!paths[0][i].reachable)
        {
            cout << "No route from planning start " << startNodeId << " to delivery point "
                 << destinations[i - 1] << "." << endl;
            return;
        }

        if (!paths[i][0].reachable)
        {
            cout << "No return route from delivery point " << destinations[i - 1]
                 << " to warehouse " << warehouseId << "." << endl;
            cout << "Please check the directed roads in logistics.txt." << endl;
            return;
        }
    }

    const double INF = numeric_limits<double>::infinity();
    const double EPSILON = 1e-9;

    vector<double> earliestWindow(k, -INF);
    vector<double> latestWindow(k, INF);

    for (int destination = 0; destination < k; destination++)
    {
        for (int orderIndex : destinationOrders[destination])
        {
            earliestWindow[destination] =
                max(earliestWindow[destination], orders[orderIndex]->earliestTime);
            latestWindow[destination] =
                min(latestWindow[destination], orders[orderIndex]->latestTime);
        }
    }

    struct TourEvaluation
    {
        bool complete;
        double totalWeight;
        double totalTravelTime;
        double completionTime;
        double totalWaitTime;
        double totalPenalty;
        int lateOrderCount;
        int lateUrgentCount;
        vector<DeliveryOrderTiming> schedule;

        TourEvaluation()
            : complete(false), totalWeight(0), totalTravelTime(0), completionTime(0),
              totalWaitTime(0), totalPenalty(0), lateOrderCount(0), lateUrgentCount(0)
        {
        }
    };

    struct RouteCandidate
    {
        vector<int> visitOrder;
        TourEvaluation evaluation;
    };

    auto evaluateTour = [&](const vector<int>& order)
    {
        TourEvaluation evaluation;

        if (static_cast<int>(order.size()) != k)
            return evaluation;

        double currentTime = startTime;
        int from = 0;

        for (int destination : order)
        {
            int to = destination + 1;

            if (!paths[from][to].reachable)
                return evaluation;

            double travelHours = pathTimes[from][to] / MINUTES_PER_HOUR;
            evaluation.totalWeight += paths[from][to].totalWeight;
            evaluation.totalTravelTime += travelHours;
            currentTime += travelHours;

            double arrivalTime = currentTime;
            double serviceStartTime = max(arrivalTime, earliestWindow[destination]);
            double waitTime = max(0.0, serviceStartTime - arrivalTime);

            evaluation.totalWaitTime += waitTime;
            currentTime = serviceStartTime;

            for (int orderIndex : destinationOrders[destination])
            {
                const Order* orderData = orders[orderIndex];

                DeliveryOrderTiming timing;
                timing.orderId = orderData->id;
                timing.destinationId = orderData->destinationId;
                timing.arrivalTime = arrivalTime;
                timing.serviceStartTime = serviceStartTime;
                timing.earliestTime = orderData->earliestTime;
                timing.latestTime = orderData->latestTime;
                timing.waitTime = waitTime;
                timing.penalty = max(0.0, serviceStartTime - orderData->latestTime);
                timing.urgent = orderData->urgent;

                if (timing.penalty > EPSILON)
                {
                    timing.status = LATE;
                    evaluation.lateOrderCount++;
                    if (timing.urgent)
                        evaluation.lateUrgentCount++;
                    evaluation.totalPenalty += timing.penalty;
                }
                else if (arrivalTime + EPSILON < orderData->earliestTime)
                {
                    timing.status = EARLY;
                }
                else
                {
                    timing.status = ON_TIME;
                }

                evaluation.schedule.push_back(timing);
            }

            from = to;
        }

        if (!paths[from][0].reachable)
            return evaluation;

        double returnHours = pathTimes[from][0] / MINUTES_PER_HOUR;
        evaluation.totalWeight += paths[from][0].totalWeight;
        evaluation.totalTravelTime += returnHours;
        currentTime += returnHours;

        evaluation.completionTime = currentTime;
        evaluation.complete = true;
        return evaluation;
    };

    auto isBetter = [](const TourEvaluation& candidate, const TourEvaluation& current)
    {
        if (!candidate.complete)
            return false;

        if (!current.complete)
            return true;

        if (candidate.lateUrgentCount != current.lateUrgentCount)
            return candidate.lateUrgentCount < current.lateUrgentCount;

        if (candidate.lateOrderCount != current.lateOrderCount)
            return candidate.lateOrderCount < current.lateOrderCount;

        if (abs(candidate.totalPenalty - current.totalPenalty) > 1e-9)
            return candidate.totalPenalty < current.totalPenalty;

        return candidate.totalWeight + 1e-9 < current.totalWeight;
    };

    auto improveTour = [&](vector<int> tour)
    {
        RouteCandidate candidate;
        candidate.visitOrder = tour;
        candidate.evaluation = evaluateTour(tour);

        bool improved = candidate.evaluation.complete;

        while (improved)
        {
            improved = false;

            for (int i = 0; i + 1 < k; i++)
            {
                for (int j = i + 1; j < k; j++)
                {
                    vector<int> nextOrder = candidate.visitOrder;
                    reverse(nextOrder.begin() + i, nextOrder.begin() + j + 1);

                    TourEvaluation nextEvaluation = evaluateTour(nextOrder);

                    if (isBetter(nextEvaluation, candidate.evaluation))
                    {
                        candidate.visitOrder.swap(nextOrder);
                        candidate.evaluation = nextEvaluation;
                        improved = true;
                    }
                }
            }
        }

        return candidate;
    };

    vector<int> nearestTour;
    nearestTour.reserve(k);
    vector<bool> used(k, false);
    int current = -1;

    for (int step = 0; step < k; step++)
    {
        int from = (current == -1) ? 0 : current + 1;
        int bestNext = -1;
        double bestSegment = INF;

        for (int next = 0; next < k; next++)
        {
            if (used[next])
                continue;

            const PathResult& segment = paths[from][next + 1];
            if (segment.reachable && segment.totalWeight < bestSegment)
            {
                bestSegment = segment.totalWeight;
                bestNext = next;
            }
        }

        if (bestNext == -1)
            break;

        used[bestNext] = true;
        nearestTour.push_back(bestNext);
        current = bestNext;
    }

    vector<int> deadlineTour(k);
    for (int i = 0; i < k; i++)
        deadlineTour[i] = i;

    sort(deadlineTour.begin(), deadlineTour.end(),
         [&](int left, int right)
         {
             if (abs(latestWindow[left] - latestWindow[right]) > EPSILON)
                 return latestWindow[left] < latestWindow[right];

             if (abs(earliestWindow[left] - earliestWindow[right]) > EPSILON)
                 return earliestWindow[left] < earliestWindow[right];

             return paths[0][left + 1].totalWeight < paths[0][right + 1].totalWeight;
         });

    vector<int> inputTour(k);
    for (int i = 0; i < k; i++)
        inputTour[i] = i;

    RouteCandidate best;
    auto considerTour = [&](const vector<int>& tour)
    {
        if (static_cast<int>(tour.size()) != k)
            return;

        RouteCandidate candidate = improveTour(tour);
        if (isBetter(candidate.evaluation, best.evaluation))
            best = candidate;
    };

    considerTour(nearestTour);
    considerTour(deadlineTour);
    considerTour(inputTour);

    if (!best.evaluation.complete)
    {
        cout << "No complete delivery route exists." << endl;
        return;
    }

    if (best.evaluation.lateOrderCount > 0)
    {
        cout << "\nNo feasible delivery route satisfies all hard time windows." << endl;
        cout << "Best candidate still has " << best.evaluation.lateUrgentCount
             << " late urgent order(s), " << best.evaluation.lateOrderCount
             << " late order(s), and total penalty " << best.evaluation.totalPenalty << " hours."
             << endl;
        cout << "Late order details:" << endl;
        for (const DeliveryOrderTiming& timing : best.evaluation.schedule)
        {
            if (timing.penalty <= EPSILON)
                continue;

            cout << "[LATE] Order " << timing.orderId << " -> node " << timing.destinationId
                 << " | service start " << formatClockTime(timing.serviceStartTime) << " | window "
                 << formatClockTime(timing.earliestTime) << "-"
                 << formatClockTime(timing.latestTime) << " | penalty " << timing.penalty
                 << " hours";
            if (timing.urgent)
                cout << " | urgent";
            cout << endl;
        }
        return;
    }

    vector<int> fullPath;
    for (size_t i = 0; i < best.visitOrder.size(); i++)
    {
        int fromIndex = (i == 0) ? 0 : best.visitOrder[i - 1] + 1;
        int toIndex = best.visitOrder[i] + 1;
        const vector<int>& segment = paths[fromIndex][toIndex].path;

        if (fullPath.empty())
            fullPath.insert(fullPath.end(), segment.begin(), segment.end());
        else
            fullPath.insert(fullPath.end(), segment.begin() + 1, segment.end());
    }

    const int returnStartIndex = static_cast<int>(fullPath.size());
    int finalIndex = best.visitOrder.back() + 1;
    const vector<int>& returnSegment = paths[finalIndex][0].path;
    fullPath.insert(fullPath.end(), returnSegment.begin() + 1, returnSegment.end());

    const double returnWeight = paths[finalIndex][0].totalWeight;
    const double returnTravelHours = paths[finalIndex][0].totalTime / MINUTES_PER_HOUR;
    const double outboundWeight = best.evaluation.totalWeight - returnWeight;
    const double outboundTravelHours = best.evaluation.totalTravelTime - returnTravelHours;

    lastDeliveryRoute.reachable = true;
    lastDeliveryRoute.timeWindowFeasible = best.evaluation.lateOrderCount == 0;
    lastDeliveryRoute.totalWeight = best.evaluation.totalWeight;
    lastDeliveryRoute.totalTravelTime = best.evaluation.totalTravelTime;
    lastDeliveryRoute.departureTime = startTime;
    lastDeliveryRoute.completionTime = best.evaluation.completionTime;
    lastDeliveryRoute.totalWaitTime = best.evaluation.totalWaitTime;
    lastDeliveryRoute.totalPenalty = best.evaluation.totalPenalty;
    lastDeliveryRoute.lateOrderCount = best.evaluation.lateOrderCount;
    lastDeliveryRoute.weightType = weightType;
    lastDeliveryRoute.path = fullPath;
    lastDeliveryRoute.returnStartIndex = returnStartIndex;
    lastDeliveryRoute.visitOrder.clear();
    lastDeliveryRoute.schedule = best.evaluation.schedule;

    for (int index : best.visitOrder)
        lastDeliveryRoute.visitOrder.push_back(destinations[index]);

    cout << "\n========== Optimized Delivery Route ==========" << endl;

    for (size_t i = 0; i < fullPath.size(); i++)
    {
        cout << fullPath[i];
        if (i + 1 < fullPath.size())
            cout << " -> ";
    }

    cout << endl;
    cout << "Outbound route " << routeMetricName(weightType) << ": " << outboundWeight
         << routeMetricUnit(weightType) << endl;
    cout << "Outbound travel time: " << outboundTravelHours << " hours" << endl;
    cout << "Return route " << routeMetricName(weightType) << ": " << returnWeight
         << routeMetricUnit(weightType) << endl;
    cout << "Return travel time: " << returnTravelHours << " hours" << endl;
    cout << "Total " << routeMetricName(weightType) << ": " << best.evaluation.totalWeight
         << routeMetricUnit(weightType) << endl;
    cout << "Total travel time: " << best.evaluation.totalTravelTime << " hours" << endl;
    cout << "Total waiting time: " << best.evaluation.totalWaitTime << " hours" << endl;
    cout << "Completion time: " << formatClockTime(best.evaluation.completionTime) << endl;

    cout << "Visited delivery points: ";
    for (size_t i = 0; i < best.visitOrder.size(); i++)
    {
        cout << destinations[best.visitOrder[i]];
        if (i + 1 < best.visitOrder.size())
            cout << " -> ";
    }
    cout << endl;

    cout << "\n========== Time Window Evaluation ==========" << endl;
    cout << "Timestamps use HH:MM; route and duration values use hours." << endl;

    for (const DeliveryOrderTiming& timing : best.evaluation.schedule)
    {
        cout << "[" << timingStatusText(timing.status) << "] Order " << timing.orderId
             << " -> node " << timing.destinationId << " | arrival "
             << formatClockTime(timing.arrivalTime) << " | window "
             << formatClockTime(timing.earliestTime) << "-" << formatClockTime(timing.latestTime)
             << " | wait " << timing.waitTime << " hours | penalty " << timing.penalty << " hours";

        if (timing.urgent)
            cout << " | urgent";

        cout << endl;
    }

    cout << "Late orders: " << best.evaluation.lateOrderCount << endl;
    cout << "Late urgent orders: " << best.evaluation.lateUrgentCount << endl;
    cout << "Total penalty: " << best.evaluation.totalPenalty << endl;
    cout << "Time-window hard constraint: SATISFIED" << endl;
    cout << "Returned to warehouse " << warehouseId << " within all delivery windows." << endl;
    cout << "Full delivery planning completed successfully!" << endl;
}

void Graph::advanceDelivery()
{
    cout << "\n===== Advance Delivery =====" << endl;

    if (!vehicleExecution.active)
    {
        cout << "Vehicle execution is not active." << endl;
        return;
    }

    if (!lastDeliveryRoute.reachable ||
        vehicleExecution.nextVisitIndex >= static_cast<int>(lastDeliveryRoute.visitOrder.size()))
    {
        cout << "No remaining delivery stop is available." << endl;
        return;
    }

    const int destinationId =
        lastDeliveryRoute.visitOrder[static_cast<size_t>(vehicleExecution.nextVisitIndex)];
    const bool completingRoute = vehicleExecution.nextVisitIndex + 1 >=
                                 static_cast<int>(lastDeliveryRoute.visitOrder.size());
    const int routeTargetId = completingRoute ? vehicleExecution.warehouseId : destinationId;
    const int previousNodeId = vehicleExecution.currentNodeId;
    const size_t traveledBefore = vehicleExecution.traveledPath.size();

    if (vehicleExecution.currentPathIndex < 0 ||
        vehicleExecution.currentPathIndex >= static_cast<int>(lastDeliveryRoute.path.size()))
    {
        vehicleExecution.currentPathIndex = 0;
    }

    int targetPathIndex = vehicleExecution.currentPathIndex;
    if (routeTargetId != vehicleExecution.currentNodeId)
    {
        bool targetFound = false;
        for (size_t pathIndex = static_cast<size_t>(vehicleExecution.currentPathIndex) + 1;
             pathIndex < lastDeliveryRoute.path.size(); ++pathIndex)
        {
            if (lastDeliveryRoute.path[pathIndex] == routeTargetId)
            {
                targetPathIndex = static_cast<int>(pathIndex);
                targetFound = true;
                break;
            }
        }

        if (!targetFound)
            targetPathIndex = -1;
    }

    if (vehicleExecution.traveledPath.empty())
        vehicleExecution.traveledPath.push_back(vehicleExecution.currentNodeId);

    if (targetPathIndex >= vehicleExecution.currentPathIndex)
    {
        for (int pathIndex = vehicleExecution.currentPathIndex + 1;
             pathIndex <= targetPathIndex; ++pathIndex)
        {
            vehicleExecution.traveledPath.push_back(
                lastDeliveryRoute.path[static_cast<size_t>(pathIndex)]);
        }
        vehicleExecution.currentPathIndex = targetPathIndex;
    }
    else
    {
        vehicleExecution.traveledPath.push_back(routeTargetId);
    }

    const size_t stepPathBegin = traveledBefore > 0 ? traveledBefore - 1 : 0;
    int stepRoadCount = 0;
    double stepDistance = 0.0;
    double stepTime = 0.0;
    double stepCost = 0.0;

    cout << "Traveled this step: ";
    for (size_t i = stepPathBegin; i < vehicleExecution.traveledPath.size(); ++i)
    {
        if (i > stepPathBegin)
            cout << " -> ";
        cout << vehicleExecution.traveledPath[i];

        if (i > stepPathBegin)
        {
            const Edge* edge = findEdge(vehicleExecution.traveledPath[i - 1],
                                        vehicleExecution.traveledPath[i]);
            if (edge)
            {
                ++stepRoadCount;
                stepDistance += edge->distance;
                stepTime += edge->time;
                stepCost += edge->cost;
            }
        }
    }
    cout << endl;
    cout << "Step roads: " << stepRoadCount << " | distance: " << stepDistance
         << " | time: " << stepTime << " minutes | cost: " << stepCost << endl;

    double serviceStartTime = vehicleExecution.currentTime;

    for (const DeliveryOrderTiming& timing : lastDeliveryRoute.schedule)
    {
        if (timing.destinationId == destinationId)
        {
            serviceStartTime = timing.serviceStartTime;
            break;
        }
    }

    int deliveredAtStop = 0;
    double deliveredQuantity = 0;
    for (int i = 0; i < orderCount; ++i)
    {
        if (orders[i]->delivered || orders[i]->destinationId != destinationId)
            continue;

        orders[i]->delivered = true;
        deliveredQuantity += orders[i]->quantity;
        ++deliveredAtStop;
    }

    vehicleExecution.deliveredOrderCount += deliveredAtStop;
    vehicleExecution.currentLoad = max(0.0, vehicleExecution.currentLoad - deliveredQuantity);
    vehicle.currentLoad = vehicleExecution.currentLoad;
    vehicleExecution.currentNodeId = destinationId;
    vehicleExecution.currentTime = serviceStartTime;
    ++vehicleExecution.nextVisitIndex;

    cout << "Delivered " << deliveredAtStop << " order(s) at node " << destinationId
         << " from node " << previousNodeId << "; cargo quantity " << deliveredQuantity << "."
         << endl;

    if (vehicleExecution.nextVisitIndex >= static_cast<int>(lastDeliveryRoute.visitOrder.size()))
    {
        vehicleExecution.currentTime = lastDeliveryRoute.completionTime;
        vehicleExecution.currentNodeId = vehicleExecution.warehouseId;
        vehicleExecution.currentLoad = 0;
        vehicle.currentLoad = 0;
        vehicleExecution.active = false;
        cout << "All remaining orders delivered; vehicle returned to warehouse "
             << vehicleExecution.warehouseId << "." << endl;
    }

    cout << getVehicleExecutionSummary() << endl;
}

void Graph::resetDeliveryExecution()
{
    for (int i = 0; i < orderCount; ++i)
    {
        orders[i]->delivered = false;
    }

    vehicle.currentLoad = 0;
    vehicleExecution = VehicleExecutionState();
    clearLastDeliveryRoute();
}
