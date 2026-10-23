#ifndef NODE_H
#define NODE_H

#include <string>

using namespace std;

class Edge;

enum NodeType
{
    WAREHOUSE,
    DELIVERY_POINT,
    TRANSFER_STATION
};

class Node
{
public:
    int id;
    string name;
    NodeType type;

    double x; // 节点横坐标
    double y; // 节点纵坐标

    Edge* firstEdge;

    Node(int i, string n, NodeType t, double px = 0, double py = 0)
    {
        id = i;
        name = n;
        type = t;

        x = px;
        y = py;

        firstEdge = nullptr;
    }
};

#endif
