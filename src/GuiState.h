#ifndef GUI_STATE_H
#define GUI_STATE_H

#include "Graph.h"

namespace GuiState
{
enum class LastPlanMode
{
    NONE,
    DIRECT,
    FULL
};

enum class TrafficReplanAction
{
    NONE,
    DIRECT,
    FULL,
    INVALID
};

inline bool isCompleteFullDeliveryRoute(const DeliveryRouteResult& route)
{
    return route.reachable && route.timeWindowFeasible && route.lateOrderCount == 0 &&
           !route.path.empty() && !route.visitOrder.empty() && !route.schedule.empty() &&
           route.returnStartIndex >= 0 &&
           route.returnStartIndex < static_cast<int>(route.path.size());
}

inline bool canRunPointToPointQuery(bool vehicleActive)
{
    return !vehicleActive;
}

inline bool canAdvanceFullDelivery(LastPlanMode mode, bool vehicleActive,
                                   const DeliveryRouteResult& route)
{
    return mode == LastPlanMode::FULL && vehicleActive &&
           isCompleteFullDeliveryRoute(route);
}

inline LastPlanMode planModeAfterAdvance(bool vehicleActive, const DeliveryRouteResult& route)
{
    return vehicleActive && isCompleteFullDeliveryRoute(route) ? LastPlanMode::FULL
                                                               : LastPlanMode::NONE;
}

inline bool canInsertUrgentOrder(LastPlanMode mode, bool vehicleActive, int warehouseId)
{
    return mode == LastPlanMode::FULL && vehicleActive && warehouseId > 0;
}

inline TrafficReplanAction trafficReplanAction(LastPlanMode mode, bool vehicleActive)
{
    if (mode == LastPlanMode::NONE)
        return vehicleActive ? TrafficReplanAction::INVALID : TrafficReplanAction::NONE;

    if (mode == LastPlanMode::DIRECT)
        return vehicleActive ? TrafficReplanAction::INVALID : TrafficReplanAction::DIRECT;

    if (mode == LastPlanMode::FULL)
        return vehicleActive ? TrafficReplanAction::FULL : TrafficReplanAction::INVALID;

    return TrafficReplanAction::INVALID;
}
} // namespace GuiState

#endif
