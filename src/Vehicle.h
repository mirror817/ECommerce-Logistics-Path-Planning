#ifndef VEHICLE_H
#define VEHICLE_H

#include <iostream>
using namespace std;

class Vehicle
{
public:
    int id;
    double capacity;
    double currentLoad;
    double departureTime;

    Vehicle(int i, double cap, double departure = 0.0)
    {
        id = i;
        capacity = cap;
        currentLoad = 0;
        departureTime = departure;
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