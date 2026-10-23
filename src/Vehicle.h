#ifndef VEHICLE_H
#define VEHICLE_H

#include <iostream>
using namespace std;

class Vehicle
{
public:
    int id;             // 车辆编号
    double capacity;    // 最大载货量
    double currentLoad; // 当前已装载货物量

    Vehicle(int i, double cap)
    {
        id = i;
        capacity = cap;
        currentLoad = 0;
    }

    bool canCarry(double quantity)
    {
        return currentLoad + quantity <= capacity;
    }

    void load(double quantity)
    {
        if (quantity <= 0)
        {
            return;
        }

        if (currentLoad + quantity > capacity)
        {
            cout << "Vehicle overloaded!" << endl;
            return;
        }

        currentLoad += quantity;

        cout << "Current load: " << currentLoad << "/" << capacity << endl;
    }
};

#endif