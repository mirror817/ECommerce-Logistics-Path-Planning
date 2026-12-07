#ifndef ORDER_H
#define ORDER_H

#include <string>
using namespace std;

class Order
{
public:
    int id;              // 订单编号
    int destinationId;   // 配送目的地节点编号
    double quantity;     // 货物数量
    double earliestTime; // 最早配送时间
    double latestTime;   // 最晚配送时间
    bool urgent;         // 是否紧急订单
    bool delivered;      // 是否已经送达

    Order(int i, int dest, double q, double earliest, double latest, bool isUrgent = false)
    {
        id = i;
        destinationId = dest;
        quantity = q;
        earliestTime = earliest;
        latestTime = latest;
        urgent = isUrgent;
        delivered = false;
    }
};

#endif
