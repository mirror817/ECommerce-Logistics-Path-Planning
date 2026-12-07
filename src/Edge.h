#ifndef EDGE_H
#define EDGE_H

enum EdgeTrafficStatus
{
    TRAFFIC_CLEAR,
    TRAFFIC_CONGESTED
};

class Edge
{
public:
    int from;
    int to;

    double baseTime;
    double time;

    double distance; // 距离
    double cost;     // 费用

    EdgeTrafficStatus trafficStatus;
    Edge* next; // 指向下一条道路

    Edge(int f, int t, double tm, double d, double c)
    {
        from = f;
        to = t;
        baseTime = tm;
        time = tm;
        distance = d;
        cost = c;
        trafficStatus = TRAFFIC_CLEAR;
        next = nullptr;
    }
};

#endif
