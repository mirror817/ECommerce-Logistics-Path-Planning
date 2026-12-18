#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include "Graph.h"
#include "GuiState.h"
#include "UiLayout.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <map>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <set>
#include <string>

namespace
{
using GuiState::LastPlanMode;
using GuiState::TrafficReplanAction;

constexpr int ID_RESULT = 106;

constexpr int ID_SHORTEST = 205;
constexpr int ID_LOWEST_COST = 206;
constexpr int ID_MATRIX = 207;
constexpr int ID_SHOW_NODES = 208;
constexpr int ID_CLEAR_OUTPUT = 209;
constexpr int ID_FULL_DISTANCE = 210;
constexpr int ID_FULL_COST = 211;
constexpr int ID_SIMULATE_TRAFFIC = 213;
constexpr int ID_ZOOM_IN = 214;
constexpr int ID_ZOOM_OUT = 215;
constexpr int ID_RESET_VIEW = 216;
constexpr int ID_FASTEST = 217;
constexpr int ID_FULL_FASTEST = 218;
constexpr int ID_ADVANCE_DELIVERY = 219;
constexpr int ID_RESET_VEHICLE_STATE = 220;
constexpr int ID_ROUTE_VIEW_PLAN = 221;
constexpr int ID_ROUTE_VIEW_BEFORE = 222;
constexpr int ID_ROUTE_VIEW_DIFF = 223;
constexpr int ID_ROUTE_VIEW_AFTER = 224;
constexpr int ID_TRAFFIC_REPLAN = 225;
constexpr int ID_NOTICE_DISMISS = 226;
constexpr int ID_NAV_OVERVIEW = 501;
constexpr int ID_NAV_NETWORK = 502;
constexpr int ID_NAV_ROUTING = 503;
constexpr int ID_NAV_ORDERS = 504;
constexpr int ID_NAV_DISPATCH = 505;
constexpr int ID_NAV_TRAFFIC = 506;
constexpr int ID_INSPECTOR_CONTEXT = 511;
constexpr int ID_TOGGLE_LOG = 513;
constexpr int ID_INSPECTOR_TITLE = 514;
constexpr int ID_INSPECTOR_CONTENT = 515;
constexpr int ID_NETWORK_NODES = 601;
constexpr int ID_NETWORK_ROADS = 602;
constexpr int ID_NETWORK_DIAGNOSTICS = 603;
constexpr int ID_NODE_VIEW_LIST = 611;
constexpr int ID_NODE_VIEW_ADD = 612;
constexpr int ID_NODE_LIST = 613;
constexpr int ID_NODE_DETAILS = 614;
constexpr int ID_NODE_DELETE = 615;
constexpr int ID_NODE_ID = 620;
constexpr int ID_NODE_NAME = 621;
constexpr int ID_NODE_TYPE = 622;
constexpr int ID_NODE_X = 623;
constexpr int ID_NODE_Y = 624;
constexpr int ID_NODE_ADD = 625;
constexpr int ID_NODE_MESSAGE = 626;
constexpr int ID_ROAD_VIEW_LIST = 630;
constexpr int ID_ROAD_VIEW_ADD = 631;
constexpr int ID_ROAD_LIST = 632;
constexpr int ID_ROAD_DETAILS = 633;
constexpr int ID_ROAD_DELETE = 634;
constexpr int ID_ROAD_FROM = 640;
constexpr int ID_ROAD_TO = 641;
constexpr int ID_ROAD_TIME = 642;
constexpr int ID_ROAD_DISTANCE = 643;
constexpr int ID_ROAD_COST = 644;
constexpr int ID_ROAD_ADD = 645;
constexpr int ID_ROAD_MESSAGE = 646;
constexpr int ID_DIAGNOSTICS_OUTPUT = 647;
constexpr int ID_ROUTING_OUTPUT = 648;
constexpr int ID_ROUTING_START = 650;
constexpr int ID_ROUTING_END = 651;
constexpr int ID_ROUTING_SWAP = 652;
constexpr int ID_ORDER_VIEW_LIST = 660;
constexpr int ID_ORDER_VIEW_ADD = 661;
constexpr int ID_ORDER_LIST = 662;
constexpr int ID_ORDER_DETAILS = 663;
constexpr int ID_ORDER_ID = 670;
constexpr int ID_ORDER_DESTINATION = 671;
constexpr int ID_ORDER_QUANTITY = 672;
constexpr int ID_ORDER_EARLIEST = 673;
constexpr int ID_ORDER_LATEST = 674;
constexpr int ID_ORDER_ADD = 675;
constexpr int ID_ORDER_MESSAGE = 676;
constexpr int ID_ORDER_REPLAN_CHECK = 677;
constexpr int ID_DISPATCH_VIEW_PLAN = 680;
constexpr int ID_DISPATCH_VIEW_EXECUTE = 681;
constexpr int ID_DISPATCH_WAREHOUSE = 682;
constexpr int ID_DISPATCH_PLAN_OUTPUT = 683;
constexpr int ID_DISPATCH_SUMMARY = 684;
constexpr int ID_DISPATCH_SCHEDULE = 685;
constexpr int ID_DISPATCH_STOP_DETAILS = 686;
constexpr int ID_DISPATCH_VIEW_HISTORY = 687;
constexpr int ID_ROUTE_HISTORY_LIST = 688;
constexpr int ID_ROUTE_HISTORY_DETAILS = 689;
constexpr int ID_TRAFFIC_SUMMARY = 690;
constexpr int ID_TRAFFIC_LIST = 691;
constexpr int ID_TRAFFIC_DETAILS = 692;
constexpr int ID_TRAFFIC_COMPARISON = 694;
constexpr int ID_TRAFFIC_DEMO = 695;
constexpr int ID_TRAFFIC_RESTORE = 696;
constexpr int ID_TRAFFIC_AUTO_TOGGLE = 697;
constexpr int ID_ROUTE_HISTORY_COMPARE = 698;
constexpr int ID_TRAFFIC_TIMER = 401;
constexpr UINT TRAFFIC_INTERVAL_MS = 30000;
constexpr double TRAFFIC_CONGESTED_FRACTION = 0.10;
constexpr double TRAFFIC_DELAY_THRESHOLD = 0.20;
constexpr int ID_GRAPH_CANVAS = 301;

const char CLASS_NAME[] = "LogisticsSystemWindow";
const char CANVAS_CLASS_NAME[] = "LogisticsGraphCanvas";
HWND g_result = nullptr;
HWND g_canvas = nullptr;
std::unique_ptr<Graph> g_graph;

LastPlanMode g_lastPlanMode = LastPlanMode::NONE;
enum class RouteViewMode
{
    PLAN,
    BEFORE,
    DIFF,
    AFTER
};
RouteViewMode g_routeViewMode = RouteViewMode::PLAN;
int g_lastStartId = 0;
int g_lastEndId = 0;
int g_lastWarehouseId = 0;
int g_lastStrategy = 1;
int g_highlightedRoadFrom = 0;
int g_highlightedRoadTo = 0;

UiLayout::ShellState g_shellState;
HWND g_navButtons[6] = {};
HWND g_inspectorContextButton = nullptr;
HWND g_inspectorTitle = nullptr;
HWND g_inspectorText = nullptr;
HWND g_logToggleButton = nullptr;
HWND g_clearOutputButton = nullptr;
HWND g_mapButtons[3] = {};
HWND g_routeViewButtons[4] = {};
HWND g_trafficReplanButton = nullptr;
HWND g_noticeDismissButton = nullptr;
HWND g_contextGroupLabel = nullptr;
std::vector<HWND> g_legacyControls;
std::vector<HWND> g_legacyButtons;
enum LegacyButtonSlot
{
    LEGACY_BUTTON_DISTANCE,
    LEGACY_BUTTON_COST,
    LEGACY_BUTTON_FASTEST,
    LEGACY_BUTTON_FULL_DISTANCE,
    LEGACY_BUTTON_FULL_COST,
    LEGACY_BUTTON_FULL_FASTEST,
    LEGACY_BUTTON_MATRIX,
    LEGACY_BUTTON_LIST,
    LEGACY_BUTTON_TRAFFIC,
    LEGACY_BUTTON_ADVANCE,
    LEGACY_BUTTON_RESET
};
HWND g_networkNodesTab = nullptr;
HWND g_networkRoadsTab = nullptr;
HWND g_networkDiagnosticsTab = nullptr;
HWND g_nodeListViewButton = nullptr;
HWND g_nodeAddViewButton = nullptr;
HWND g_nodeList = nullptr;
HWND g_nodeDetails = nullptr;
HWND g_nodeDeleteButton = nullptr;
HWND g_nodeFormLabels[5] = {};
HWND g_nodeFormInputs[5] = {};
HWND g_nodeTypeCombo = nullptr;
HWND g_nodeAddButton = nullptr;
HWND g_nodeFormMessage = nullptr;
std::vector<HWND> g_nodeControls;
HWND g_roadListViewButton = nullptr;
HWND g_roadAddViewButton = nullptr;
HWND g_roadList = nullptr;
HWND g_roadDetails = nullptr;
HWND g_roadDeleteButton = nullptr;
HWND g_roadFromCombo = nullptr;
HWND g_roadToCombo = nullptr;
HWND g_roadFormLabels[5] = {};
HWND g_roadFormInputs[3] = {};
HWND g_roadAddButton = nullptr;
HWND g_roadFormMessage = nullptr;
std::vector<HWND> g_roadControls;
HWND g_diagnosticsOutput = nullptr;
HWND g_routingOutput = nullptr;
HWND g_routingStartLabel = nullptr;
HWND g_routingEndLabel = nullptr;
HWND g_routingStartCombo = nullptr;
HWND g_routingEndCombo = nullptr;
HWND g_routingSwapButton = nullptr;
std::vector<HWND> g_routingControls;
HWND g_orderListViewButton = nullptr;
HWND g_orderAddViewButton = nullptr;
HWND g_orderList = nullptr;
HWND g_orderDetails = nullptr;
HWND g_orderStatusLabel = nullptr;
HWND g_orderDestinationCombo = nullptr;
HWND g_orderFormLabels[5] = {};
HWND g_orderFormInputs[4] = {};
HWND g_orderAddButton = nullptr;
HWND g_orderFormMessage = nullptr;
HWND g_orderReplanCheck = nullptr;
std::vector<HWND> g_orderControls;
HWND g_dispatchPlanViewButton = nullptr;
HWND g_dispatchExecuteViewButton = nullptr;
HWND g_dispatchHistoryViewButton = nullptr;
HWND g_dispatchWarehouseLabel = nullptr;
HWND g_dispatchWarehouseCombo = nullptr;
HWND g_dispatchPlanStatus = nullptr;
HWND g_dispatchPlanOutput = nullptr;
HWND g_dispatchSummary = nullptr;
HWND g_dispatchSchedule = nullptr;
HWND g_dispatchStopDetails = nullptr;
HWND g_routeHistoryList = nullptr;
HWND g_routeHistoryDetails = nullptr;
HWND g_routeHistoryCompareButton = nullptr;
std::vector<HWND> g_dispatchControls;
HWND g_trafficSummary = nullptr;
HWND g_trafficList = nullptr;
HWND g_trafficDetails = nullptr;
HWND g_trafficAutoStatus = nullptr;
HWND g_trafficComparisonOutput = nullptr;
HWND g_trafficDemoButton = nullptr;
HWND g_trafficRestoreButton = nullptr;
std::vector<HWND> g_trafficControls;
std::unique_ptr<Graph> g_savedGraph;
bool g_demoScenarioActive = false;
bool g_trafficAutoUpdateEnabled = true;
bool g_savedTrafficAutoUpdateEnabled = true;
std::vector<GuiState::RouteRevision> g_routeHistory;
std::vector<GuiState::RouteRevision> g_savedRouteHistory;
int g_nextRouteVersion = 1;
int g_savedNextRouteVersion = 1;
int g_selectedRouteHistoryIndex = -1;
LastPlanMode g_savedPlanMode = LastPlanMode::NONE;
int g_savedStartId = 0;
int g_savedEndId = 0;
int g_savedWarehouseId = 0;
int g_savedStrategy = ROUTE_WEIGHT_DISTANCE;
int g_savedHighlightedRoadFrom = 0;
int g_savedHighlightedRoadTo = 0;
RouteViewMode g_savedRouteViewMode = RouteViewMode::PLAN;

struct TrafficRouteMetrics
{
    double distance = 0.0;
    double cost = 0.0;
    double time = 0.0;
};

struct TrafficComparisonSnapshot
{
    bool valid = false;
    bool failed = false;
    std::string statusText = "Run traffic simulation with an active route to compare routes.";
    std::string triggerText;
    std::vector<std::pair<int, int>> triggerRoads;
    int triggerNodeId = 0;
    DeliveryRouteResult beforeRoute;
    DeliveryRouteResult afterRoute;
    GuiState::RouteDifference routeDifference;
    TrafficRouteMetrics beforeMetrics;
    TrafficRouteMetrics afterMetrics;
    bool hasWithoutReplanMetrics = false;
    TrafficRouteMetrics withoutReplanMetrics;
    int changedActiveRoads = 0;
    int affectedActiveRoads = 0;
};

struct PendingTrafficImpact
{
    bool valid = false;
    DeliveryRouteResult routeBefore;
    TrafficRouteMetrics beforeMetrics;
    TrafficRouteMetrics afterTrafficMetrics;
    int changedActiveRoads = 0;
    int affectedActiveRoads = 0;
    std::vector<std::pair<int, int>> changedRoads;
    std::string triggerText;
};

TrafficComparisonSnapshot g_trafficComparison;
TrafficComparisonSnapshot g_savedTrafficComparison;
PendingTrafficImpact g_pendingTrafficImpact;
PendingTrafficImpact g_savedPendingTrafficImpact;

enum class RouteNoticeKind
{
    NONE,
    INFO,
    SUCCESS,
    WARNING
};

struct RouteNotice
{
    bool visible = false;
    RouteNoticeKind kind = RouteNoticeKind::NONE;
    std::string text;
};

RouteNotice g_routeNotice;

bool routeComparisonAvailable()
{
    return g_trafficComparison.valid && g_trafficComparison.beforeRoute.reachable &&
           g_trafficComparison.afterRoute.reachable;
}

bool routeComparisonHasBefore()
{
    return (g_trafficComparison.valid || g_trafficComparison.failed) &&
           g_trafficComparison.beforeRoute.reachable;
}

void applyTrafficTimerState(HWND hwnd)
{
    if (!hwnd)
        return;

    if (g_trafficAutoUpdateEnabled)
        SetTimer(hwnd, ID_TRAFFIC_TIMER, TRAFFIC_INTERVAL_MS, nullptr);
    else
        KillTimer(hwnd, ID_TRAFFIC_TIMER);
}

void refreshShellState(HWND hwnd);
void applyUiLayout(HWND hwnd);
void updateContextPanelVisibility(HWND hwnd);
void refreshNodeList();
void refreshNodeInspector();
void refreshRoadList();
void refreshRoadInspector();
void refreshRoadNodeCombos();
void refreshRoutingNodeCombos();
void refreshRoutingControlState();
void refreshOrderList();
void refreshOrderInspector();
void refreshOrderDestinationCombo();
void refreshDispatchView();
void refreshDispatchControlState();
void refreshTrafficView();
TrafficRouteMetrics calculateDisplayRouteMetrics(const DeliveryRouteResult& route);

void clearRouteNotice()
{
    g_routeNotice = RouteNotice();
}

void setRouteNotice(RouteNoticeKind kind, const std::string& text)
{
    g_routeNotice.visible = true;
    g_routeNotice.kind = kind;
    g_routeNotice.text = text;
}

std::string formatSignedMinutes(double delta)
{
    std::ostringstream formatted;
    formatted << std::fixed << std::setprecision(1);
    if (delta > 0.05)
        formatted << '+';
    formatted << delta << " min";
    return formatted.str();
}

std::string buildRouteChangeNotice(const TrafficRouteMetrics& beforeMetrics,
                                   const TrafficRouteMetrics& afterMetrics,
                                   const GuiState::RouteDifference& difference,
                                   const TrafficRouteMetrics* withoutReplanMetrics = nullptr)
{
    const bool pathChanged = !difference.addedEdges.empty() ||
                             !difference.removedEdges.empty() ||
                             !difference.stopOrderChanges.empty();
    const double delta = afterMetrics.time - beforeMetrics.time;
    std::ostringstream notice;
    if (withoutReplanMetrics)
    {
        const double savedMinutes = withoutReplanMetrics->time - afterMetrics.time;
        const double savedPercent =
            withoutReplanMetrics->time > 1e-9
                ? savedMinutes / withoutReplanMetrics->time * 100.0
                : 0.0;
        notice << (pathChanged ? "Route changed" : "Route unchanged") << " | replan "
               << (savedMinutes >= -0.05 ? "saves " : "adds ") << std::fixed
               << std::setprecision(1) << std::abs(savedMinutes) << " min ("
               << std::setprecision(0) << std::abs(savedPercent)
               << "%) vs keeping affected route";
        if (pathChanged)
        {
            notice << " | " << difference.addedEdges.size() << " added, "
                   << difference.removedEdges.size() << " removed, "
                   << difference.stopOrderChanges.size() << " stop changes";
        }
        return notice.str();
    }

    if (pathChanged)
    {
        notice << "Route changed | " << difference.addedEdges.size() << " added, "
               << difference.removedEdges.size() << " removed, "
               << difference.stopOrderChanges.size() << " stop changes";
    }
    else
    {
        notice << "Route unchanged";
    }

    if (std::abs(delta) > 0.05)
    {
        notice << " | time " << std::fixed << std::setprecision(1)
               << beforeMetrics.time << " -> " << afterMetrics.time << " min ("
               << formatSignedMinutes(delta) << ")";
    }
    else
    {
        notice << " | time unchanged";
    }
    return notice.str();
}

void resetRouteHistory()
{
    g_routeHistory.clear();
    g_nextRouteVersion = 1;
    g_selectedRouteHistoryIndex = -1;
}

int appendRevisionForRoute(const std::string& trigger,
                           const DeliveryRouteResult& route, bool success)
{
    const TrafficRouteMetrics metrics = calculateDisplayRouteMetrics(route);
    const int version =
        GuiState::appendRouteRevision(g_routeHistory, g_nextRouteVersion, trigger, success,
                                      metrics.distance, metrics.cost, metrics.time, route);
    g_selectedRouteHistoryIndex = static_cast<int>(g_routeHistory.size()) - 1;
    return version;
}

void setRouteComparisonSnapshot(const DeliveryRouteResult& beforeRoute,
                                const DeliveryRouteResult& afterRoute,
                                const TrafficRouteMetrics& beforeMetrics,
                                const TrafficRouteMetrics& afterMetrics,
                                int changedActiveRoads, int affectedActiveRoads,
                                const std::string& statusText,
                                const std::string& triggerText,
                                const std::vector<std::pair<int, int>>& triggerRoads,
                                int triggerNodeId, bool failed = false,
                                const TrafficRouteMetrics* withoutReplanMetrics = nullptr)
{
    g_trafficComparison = TrafficComparisonSnapshot();
    g_trafficComparison.beforeRoute = beforeRoute;
    g_trafficComparison.afterRoute = afterRoute;
    g_trafficComparison.beforeMetrics = beforeMetrics;
    g_trafficComparison.afterMetrics = afterMetrics;
    if (withoutReplanMetrics)
    {
        g_trafficComparison.hasWithoutReplanMetrics = true;
        g_trafficComparison.withoutReplanMetrics = *withoutReplanMetrics;
    }
    g_trafficComparison.routeDifference =
        GuiState::buildRouteDifference(beforeRoute, afterRoute);
    g_trafficComparison.changedActiveRoads = changedActiveRoads;
    g_trafficComparison.affectedActiveRoads = affectedActiveRoads;
    g_trafficComparison.statusText = statusText;
    g_trafficComparison.triggerText = triggerText;
    g_trafficComparison.triggerRoads = triggerRoads;
    g_trafficComparison.triggerNodeId = triggerNodeId;
    g_trafficComparison.failed = failed;
    g_trafficComparison.valid =
        !failed && beforeRoute.reachable && afterRoute.reachable;
    g_routeViewMode =
        g_trafficComparison.valid
            ? RouteViewMode::DIFF
            : (g_trafficComparison.failed && beforeRoute.reachable ? RouteViewMode::BEFORE
                                                                    : RouteViewMode::PLAN);

    if (g_trafficComparison.failed)
    {
        setRouteNotice(RouteNoticeKind::WARNING,
                       "Replan failed | previous route retained");
    }
    else if (g_trafficComparison.valid)
    {
        const bool pathChanged = !g_trafficComparison.routeDifference.addedEdges.empty() ||
                                 !g_trafficComparison.routeDifference.removedEdges.empty() ||
                                 !g_trafficComparison.routeDifference.stopOrderChanges.empty();
        setRouteNotice(pathChanged ? RouteNoticeKind::SUCCESS : RouteNoticeKind::INFO,
                       buildRouteChangeNotice(beforeMetrics, afterMetrics,
                                              g_trafficComparison.routeDifference,
                                              withoutReplanMetrics));
    }
    else
    {
        clearRouteNotice();
    }
}

bool isRoadHighlighted(int from, int to)
{
    return g_highlightedRoadFrom != 0 && g_highlightedRoadTo != 0 &&
           from == g_highlightedRoadFrom && to == g_highlightedRoadTo;
}

struct CanvasViewState
{
    double zoom = 1.0;
    double panX = 0.0;
    double panY = 0.0;
    bool dragging = false;
    POINT lastMouse = {0, 0};
};

CanvasViewState g_canvasView;

void clearGuiPlanContext(std::string& output, bool topologyChanged, bool executionWasActive)
{
    if (!topologyChanged)
        return;

    g_lastPlanMode = LastPlanMode::NONE;
    g_lastStartId = 0;
    g_lastEndId = 0;
    g_lastWarehouseId = 0;
    g_lastStrategy = ROUTE_WEIGHT_DISTANCE;
    g_trafficComparison = TrafficComparisonSnapshot();
    g_pendingTrafficImpact = PendingTrafficImpact();
    g_routeViewMode = RouteViewMode::PLAN;
    clearRouteNotice();
    resetRouteHistory();

    if (executionWasActive && g_graph && !g_graph->getVehicleExecutionState().active)
    {
        output += "\nVehicle execution plan invalidated by graph change. "
                  "Completed delivery history is preserved.";
    }
}

std::string formatClockTime(double hours)
{
    if (!std::isfinite(hours))
        return "--:--";

    const long long totalMinutes =
        static_cast<long long>(std::llround(std::max(0.0, hours) * 60.0));
    std::ostringstream formatted;
    formatted << std::setfill('0') << std::setw(2) << totalMinutes / 60 << ':' << std::setw(2)
              << totalMinutes % 60;
    return formatted.str();
}

std::string getText(HWND control)
{
    int length = GetWindowTextLengthA(control);
    std::string value(static_cast<size_t>(length) + 1, '\0');
    GetWindowTextA(control, value.data(), length + 1);
    value.resize(static_cast<size_t>(length));
    return value;
}

int strategyForCommand(int command)
{
    if (command == ID_SHORTEST || command == ID_FULL_DISTANCE)
        return ROUTE_WEIGHT_DISTANCE;

    if (command == ID_LOWEST_COST || command == ID_FULL_COST)
        return ROUTE_WEIGHT_COST;

    return ROUTE_WEIGHT_TIME;
}

const char* routeMetricName(int weightType)
{
    if (weightType == ROUTE_WEIGHT_DISTANCE)
        return "distance";

    if (weightType == ROUTE_WEIGHT_COST)
        return "cost";

    return "travel time";
}

const char* routeMetricShortName(int weightType)
{
    if (weightType == ROUTE_WEIGHT_DISTANCE)
        return "D";

    if (weightType == ROUTE_WEIGHT_COST)
        return "C";

    return "T";
}

const char* routeMetricUnit(int weightType)
{
    return weightType == ROUTE_WEIGHT_TIME ? " min" : "";
}


bool parseIntControl(HWND control, int& value)
{
    BOOL translated = FALSE;
    const UINT parsed = GetDlgItemInt(GetParent(control), GetDlgCtrlID(control), &translated, TRUE);
    if (!translated)
        return false;

    value = static_cast<int>(parsed);
    return true;
}

bool parseDoubleControl(HWND control, double& value)
{
    const std::string text = getText(control);
    if (text.empty())
        return false;

    char* end = nullptr;
    const double parsed = std::strtod(text.c_str(), &end);
    if (end == text.c_str() || *end != '\0' || !std::isfinite(parsed))
        return false;

    value = parsed;
    return true;
}

std::string formatOutput(const std::string& text)
{
    std::string formatted;
    formatted.reserve(text.size() + 16);

    for (size_t i = 0; i < text.size(); ++i)
    {
        if (text[i] == '|')
        {
            // Graph startup messages may use | as a separator. Display each
            // message on its own line in the GUI.
            while (!formatted.empty() && formatted.back() == ' ')
                formatted.pop_back();
            formatted += "\r\n";
            while (i + 1 < text.size() && text[i + 1] == ' ')
                ++i;
        }
        else if (text[i] == '\n')
        {
            if (formatted.empty() || formatted.back() != '\r')
                formatted += '\r';
            formatted += '\n';
        }
        else
        {
            formatted += text[i];
        }
    }

    return formatted;
}

void showResult(const std::string& text)
{
    if (!g_result)
        return;

    const std::string formatted = formatOutput(text);
    if (formatted.empty())
        return;

    const int currentLength = GetWindowTextLengthA(g_result);
    SendMessageA(g_result, EM_SETSEL, currentLength, currentLength);
    if (currentLength > 0)
        SendMessageA(g_result, EM_REPLACESEL, FALSE,
                     reinterpret_cast<LPARAM>("\r\n\r\n"));
    SendMessageA(g_result, EM_REPLACESEL, FALSE,
                 reinterpret_cast<LPARAM>(formatted.c_str()));
    const int newLength = GetWindowTextLengthA(g_result);
    SendMessageA(g_result, EM_SETSEL, newLength, newLength);
    SendMessageA(g_result, EM_SCROLLCARET, 0, 0);
    SendMessageA(g_result, WM_VSCROLL, SB_BOTTOM, 0);
    InvalidateRect(g_result, nullptr, TRUE);
}

void showDiagnosticResult(const std::string& text)
{
    if (!g_diagnosticsOutput)
        return;

    SetWindowTextA(g_diagnosticsOutput, formatOutput(text).c_str());
    SendMessageA(g_diagnosticsOutput, EM_SETSEL, 0, 0);
    SendMessageA(g_diagnosticsOutput, EM_SCROLLCARET, 0, 0);
    SendMessageA(g_diagnosticsOutput, WM_VSCROLL, SB_TOP, 0);
    SendMessageA(g_diagnosticsOutput, WM_HSCROLL, SB_LEFT, 0);
    InvalidateRect(g_diagnosticsOutput, nullptr, TRUE);
}

void showRoutingResult(const std::string& text)
{
    if (!g_routingOutput)
        return;

    SetWindowTextA(g_routingOutput, formatOutput(text).c_str());
    SendMessageA(g_routingOutput, EM_SETSEL, 0, 0);
    SendMessageA(g_routingOutput, EM_SCROLLCARET, 0, 0);
    SendMessageA(g_routingOutput, WM_VSCROLL, SB_TOP, 0);
    InvalidateRect(g_routingOutput, nullptr, TRUE);
}

std::string formatAdjacencyMatrixForDisplay()
{
    if (!g_graph)
        return "No graph data.";

    std::vector<const Node*> nodes;
    nodes.reserve(static_cast<size_t>(g_graph->getNodeCount()));
    int maxNodeId = 0;
    for (int i = 0; i < g_graph->getNodeCount(); ++i)
    {
        const Node* node = g_graph->getNodeAt(i);
        nodes.push_back(node);
        maxNodeId = std::max(maxNodeId, node->id);
    }

    int idWidth = 1;
    for (int value = std::max(1, maxNodeId); value >= 10; value /= 10)
        ++idWidth;
    const int labelWidth = idWidth + 2;
    const int cellWidth = std::max(4, idWidth + 2);

    std::ostringstream matrix;
    matrix << std::setw(labelWidth) << "";
    for (const Node* node : nodes)
        matrix << std::setw(cellWidth) << node->id;
    matrix << "\r\n";

    for (const Node* from : nodes)
    {
        matrix << std::setw(labelWidth) << from->id;
        for (const Node* to : nodes)
            matrix << std::setw(cellWidth)
                   << (g_graph->findEdge(from->id, to->id) ? 1 : 0);
        matrix << "\r\n";
    }
    return matrix.str();
}

template <typename Action> std::string captureOutput(Action action)
{
    std::ostringstream stream;
    std::streambuf* oldBuffer = std::cout.rdbuf(stream.rdbuf());
    try
    {
        action();
    }
    catch (...)
    {
        std::cout.rdbuf(oldBuffer);
        throw;
    }
    std::cout.rdbuf(oldBuffer);
    return stream.str();
}

std::string replanActiveRoute(bool& succeeded)
{
    succeeded = false;
    if (!g_graph)
        return "No active route to replan.";

    const TrafficReplanAction action =
        GuiState::trafficReplanAction(g_lastPlanMode,
                                     g_graph->getVehicleExecutionState().active);

    if (action == TrafficReplanAction::NONE)
        return "No active route to replan.";

    if (action == TrafficReplanAction::INVALID)
        return "Traffic replan skipped: route mode and vehicle execution state are inconsistent.";

    if (action == TrafficReplanAction::DIRECT)
    {
        return captureOutput([&] {
            succeeded =
                g_graph->replanDirectRoute(g_lastStartId, g_lastEndId, g_lastStrategy);
        });
    }

    return captureOutput([&] {
        succeeded = g_graph->replanFullDelivery(g_lastWarehouseId, g_lastStrategy);
    });
}

void simulateTrafficAndRefresh(bool automatic)
{
    if (!g_graph)
        return;

    const VehicleExecutionState executionBefore = g_graph->getVehicleExecutionState();
    const DeliveryRouteResult routeBefore =
        GuiState::remainingRouteForComparison(g_graph->getLastDeliveryRoute(),
                                              executionBefore);
    const TrafficRouteMetrics metricsBefore = calculateDisplayRouteMetrics(routeBefore);
    g_trafficComparison = TrafficComparisonSnapshot();
    g_pendingTrafficImpact = PendingTrafficImpact();
    g_routeViewMode = RouteViewMode::PLAN;
    clearRouteNotice();
    const std::vector<int>& activePath = routeBefore.path;
    std::vector<double> previousActivePathTimes;
    previousActivePathTimes.reserve(activePath.size());
    for (size_t i = 0; i + 1 < activePath.size(); ++i)
    {
        const Edge* edge = g_graph->findEdge(activePath[i], activePath[i + 1]);
        previousActivePathTimes.push_back(edge ? edge->time : 0.0);
    }

    const int intervalPercent = static_cast<int>(TRAFFIC_DELAY_THRESHOLD * 100.0 + 0.5);
    const int changedCount =
        g_graph->simulateTrafficChange(TRAFFIC_CONGESTED_FRACTION, TRAFFIC_DELAY_THRESHOLD);
    const TrafficReplanAction replanAction =
        GuiState::trafficReplanAction(g_lastPlanMode,
                                     g_graph->getVehicleExecutionState().active);
    int changedActiveEdges = 0;
    int affectedActiveEdges = 0;
    std::vector<std::pair<int, int>> changedRouteRoads;

    for (size_t i = 0; i + 1 < activePath.size(); ++i)
    {
        const Edge* edge = g_graph->findEdge(activePath[i], activePath[i + 1]);
        const bool roadTimeChanged =
            edge && std::abs(edge->time - previousActivePathTimes[i]) > 1e-9;
        if (roadTimeChanged)
        {
            ++changedActiveEdges;
            const std::pair<int, int> road = {activePath[i], activePath[i + 1]};
            if (std::find(changedRouteRoads.begin(), changedRouteRoads.end(), road) ==
                changedRouteRoads.end())
            {
                changedRouteRoads.push_back(road);
            }
        }

        if (!edge || edge->trafficStatus != TRAFFIC_CONGESTED)
            continue;

        const double minimumDelayedTime = edge->baseTime * (1.0 + TRAFFIC_DELAY_THRESHOLD);
        if (edge->time + 1e-9 >= minimumDelayedTime)
            ++affectedActiveEdges;
    }

    std::ostringstream report;
    report << (automatic ? "[Automatic traffic update]" : "[Traffic simulation]") << "\n";
    report << changedCount << " congested directed roads; travel time increased by "
           << intervalPercent << "%.\n";

    if (replanAction == TrafficReplanAction::NONE)
    {
        g_trafficComparison.statusText =
            "No active route is available for traffic comparison.";
        report << "No active route is available for replanning.\n";
    }
    else if (replanAction == TrafficReplanAction::INVALID)
    {
        g_trafficComparison.statusText =
            "Traffic comparison skipped because route mode and vehicle state are inconsistent.";
        report << "Traffic replan skipped: route mode and vehicle execution state are "
                  "inconsistent.\n";
    }
    else if (changedActiveEdges == 0)
    {
        g_trafficComparison.statusText =
            "No active-route road changed; route comparison is unchanged.";
        report << "No active-route road reached the " << intervalPercent
               << "% delay threshold; route timing is unchanged.\n";
    }
    else
    {
        if (affectedActiveEdges > 0)
        {
            report << affectedActiveEdges << " active-route road(s) reached the "
                   << intervalPercent << "% delay threshold.\n";
        }
        else
        {
            report << changedActiveEdges
                   << " active-route road(s) changed without a new "
                   << intervalPercent << "% delay; refreshing route timing.\n";
        }
        const TrafficRouteMetrics afterTrafficMetrics =
            calculateDisplayRouteMetrics(routeBefore);
        std::ostringstream triggerText;
        if (affectedActiveEdges > 0)
        {
            triggerText << "Traffic congestion reached " << affectedActiveEdges
                        << " active-route road(s).";
        }
        else
        {
            triggerText << "Travel time changed on " << changedActiveEdges
                        << " active-route road(s).";
        }

        g_pendingTrafficImpact.valid = routeBefore.reachable;
        g_pendingTrafficImpact.routeBefore = routeBefore;
        g_pendingTrafficImpact.beforeMetrics = metricsBefore;
        g_pendingTrafficImpact.afterTrafficMetrics = afterTrafficMetrics;
        g_pendingTrafficImpact.changedActiveRoads = changedActiveEdges;
        g_pendingTrafficImpact.affectedActiveRoads = affectedActiveEdges;
        g_pendingTrafficImpact.changedRoads = changedRouteRoads;
        g_pendingTrafficImpact.triggerText = triggerText.str();
        g_trafficComparison.statusText =
            "Traffic changed the current route cost. The route has not been replanned.";
        std::ostringstream notice;
        notice << "Route affected | time " << std::fixed << std::setprecision(1)
               << metricsBefore.time << " -> " << afterTrafficMetrics.time << " min ("
               << formatSignedMinutes(afterTrafficMetrics.time - metricsBefore.time)
               << ") | click Replan";
        setRouteNotice(RouteNoticeKind::INFO, notice.str());
        report << "Current route remains unchanged. Estimated route time is "
               << std::fixed << std::setprecision(2) << metricsBefore.time << " -> "
               << afterTrafficMetrics.time << " min.\n";
        report << "Select Replan Route when you want to generate and compare a new route.\n";
    }

    showResult(report.str());
    if (g_shellState.inspectorPage == UiLayout::InspectorPage::CONTEXT &&
        g_shellState.activeModule == UiLayout::Module::NETWORK &&
        g_shellState.networkPage == UiLayout::NetworkPage::ROADS)
    {
        refreshRoadList();
    }
    refreshTrafficView();
    InvalidateRect(g_canvas, nullptr, TRUE);
    refreshShellState(GetParent(g_canvas));
}

void replanPendingTrafficRoute()
{
    if (!g_graph)
        return;

    if (!g_pendingTrafficImpact.valid)
    {
        showResult("No pending traffic impact is available for replanning.");
        return;
    }

    const PendingTrafficImpact impact = g_pendingTrafficImpact;
    bool replanSucceeded = false;
    std::ostringstream report;
    report << "Replanning the active "
           << (g_lastPlanMode == LastPlanMode::FULL ? "full delivery" : "direct")
           << " route...\n";
    report << replanActiveRoute(replanSucceeded);

    const DeliveryRouteResult routeAfter = g_graph->getLastDeliveryRoute();
    if (!routeAfter.reachable)
        g_lastPlanMode = LastPlanMode::NONE;
    const bool comparisonReady =
        replanSucceeded && impact.routeBefore.reachable && routeAfter.reachable;
    const TrafficRouteMetrics metricsAfter =
        comparisonReady ? calculateDisplayRouteMetrics(routeAfter) : impact.beforeMetrics;

    setRouteComparisonSnapshot(
        impact.routeBefore, comparisonReady ? routeAfter : impact.routeBefore,
        impact.beforeMetrics, metricsAfter, impact.changedActiveRoads,
        impact.affectedActiveRoads,
        comparisonReady
            ? "Traffic replan comparison ready."
            : "Traffic replan failed; the previous route was retained.",
        impact.triggerText, impact.changedRoads, 0, !comparisonReady,
        comparisonReady ? &impact.afterTrafficMetrics : nullptr);
    appendRevisionForRoute(comparisonReady ? "Traffic replan" : "Traffic replan failed",
                           routeAfter, comparisonReady);
    g_pendingTrafficImpact = PendingTrafficImpact();

    if (!comparisonReady)
        report << "\nReplanning failed; the previous route was retained.\n";
    else
        report << "\nNew route is ready. Use Plan, Before, Diff, or After to inspect the result.\n";

    g_shellState.selectedDispatchStopIndex = 0;
    refreshDispatchView();
    refreshTrafficView();
    showResult(report.str());
    InvalidateRect(g_canvas, nullptr, TRUE);
    refreshShellState(GetParent(g_canvas));
}

HWND createLabel(HWND parent, HINSTANCE instance, const char* text, int x, int y,
                 int width = 125)
{
    return CreateWindowA("STATIC", text, WS_CHILD | WS_VISIBLE, x, y, width, 24, parent, nullptr,
                         instance, nullptr);
}

HWND createInput(HWND parent, HINSTANCE instance, int id, int x, int y, int width = 190,const char* initialText = "")
{
    return CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", initialText,
                           WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, x, y, width, 25,
                           parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance,
                           nullptr);
}

HWND createButton(HWND parent, HINSTANCE instance, const char* text, int id, int x, int y,
                  int width = 170)
{
    return CreateWindowA("BUTTON", text, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, x, y,
                         width, 34, parent,
                         reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance, nullptr);
}

HWND createOwnerButton(HWND parent, HINSTANCE instance, const char* text, int id, int x, int y,
                       int width, int height)
{
    return CreateWindowA("BUTTON", text, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, x, y,
                         width, height, parent,
                         reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance, nullptr);
}

void trackLegacyControl(HWND control)
{
    if (control)
        g_legacyControls.push_back(control);
}

bool legacyControlHasFocus()
{
    const HWND focused = GetFocus();
    return std::find(g_legacyControls.begin(), g_legacyControls.end(), focused) !=
           g_legacyControls.end();
}

int countGraphRoads()
{
    if (!g_graph)
        return 0;

    int count = 0;
    for (int i = 0; i < g_graph->getNodeCount(); ++i)
    {
        const Node* node = g_graph->getNodeAt(i);
        for (const Edge* edge = node->firstEdge; edge; edge = edge->next)
            ++count;
    }
    return count;
}

int countCongestedRoads()
{
    if (!g_graph)
        return 0;

    int count = 0;
    for (int i = 0; i < g_graph->getNodeCount(); ++i)
    {
        const Node* node = g_graph->getNodeAt(i);
        for (const Edge* edge = node->firstEdge; edge; edge = edge->next)
        {
            if (edge->trafficStatus == TRAFFIC_CONGESTED)
                ++count;
        }
    }
    return count;
}

const char* planModeText(LastPlanMode mode)
{
    if (mode == LastPlanMode::DIRECT)
        return "Direct";
    if (mode == LastPlanMode::FULL)
        return "Full Delivery";
    return "None";
}

void refreshInspectorContent()
{
    if (!g_graph || !g_inspectorTitle || !g_inspectorText)
        return;

    const char* title = UiLayout::moduleTitle(g_shellState.activeModule);
    SetWindowTextA(g_inspectorTitle, title);

    std::ostringstream summary;
    summary << title << "\r\n\r\n";
    summary << "Nodes: " << g_graph->getNodeCount() << "\r\n";
    summary << "Roads: " << countGraphRoads() << "\r\n";
    summary << "Orders: " << g_graph->getOrderCount() << "\r\n";
    summary << "Congested roads: " << countCongestedRoads() << "\r\n";
    summary << "Vehicle: "
            << (g_graph->getVehicleExecutionState().active ? "Running" : "Idle") << "\r\n";
    summary << "Plan: " << planModeText(g_lastPlanMode) << "\r\n";

    if (g_shellState.activeModule == UiLayout::Module::DISPATCH)
    {
        const VehicleExecutionState& execution = g_graph->getVehicleExecutionState();
        summary << "\r\nDelivered: " << execution.deliveredOrderCount << "/"
                << execution.totalOrderCount << "\r\n";
        summary << "Load: " << std::fixed << std::setprecision(1) << execution.currentLoad
                << "/" << g_graph->getVehicleCapacity();
    }
    else if (g_shellState.activeModule == UiLayout::Module::TRAFFIC)
    {
        summary << "\r\nAutomatic traffic update: 30 seconds";
    }

    SetWindowTextA(g_inspectorText, summary.str().c_str());
}

void refreshRouteViewButtons()
{
    if (!g_graph)
        return;

    const bool routeReachable = g_graph->getLastDeliveryRoute().reachable;
    const bool comparisonAvailable = routeComparisonAvailable();
    const bool comparisonHasBefore = routeComparisonHasBefore();
    if (g_routeViewMode != RouteViewMode::PLAN &&
        !(g_routeViewMode == RouteViewMode::BEFORE && comparisonHasBefore) &&
        !comparisonAvailable)
    {
        g_routeViewMode = RouteViewMode::PLAN;
    }
    if (g_routeViewMode == RouteViewMode::PLAN && !routeReachable && comparisonHasBefore &&
        !comparisonAvailable)
    {
        g_routeViewMode = RouteViewMode::BEFORE;
    }

    if (g_routeViewButtons[0])
        EnableWindow(g_routeViewButtons[0], routeReachable || comparisonAvailable);
    if (g_routeViewButtons[1])
        EnableWindow(g_routeViewButtons[1], comparisonHasBefore);
    if (g_routeViewButtons[2])
        EnableWindow(g_routeViewButtons[2], comparisonAvailable);
    if (g_routeViewButtons[3])
        EnableWindow(g_routeViewButtons[3], comparisonAvailable);
    for (HWND button : g_routeViewButtons)
    {
        if (button)
            InvalidateRect(button, nullptr, TRUE);
    }
}

void refreshTrafficReplanButton()
{
    if (!g_trafficReplanButton || !g_graph)
        return;

    const TrafficReplanAction action =
        GuiState::trafficReplanAction(g_lastPlanMode,
                                     g_graph->getVehicleExecutionState().active);
    const bool enabled = g_pendingTrafficImpact.valid &&
                         action != TrafficReplanAction::NONE &&
                         action != TrafficReplanAction::INVALID;
    EnableWindow(g_trafficReplanButton, enabled ? TRUE : FALSE);
}

void refreshShellState(HWND hwnd)
{
    refreshInspectorContent();
    refreshRouteViewButtons();
    refreshTrafficReplanButton();
    if (g_noticeDismissButton)
        ShowWindow(g_noticeDismissButton, g_routeNotice.visible ? SW_SHOW : SW_HIDE);

    if (g_logToggleButton)
        SetWindowTextA(g_logToggleButton, g_shellState.logExpanded ? "Hide Log" : "Show Log");

    refreshRoutingControlState();
    refreshDispatchControlState();
    for (HWND button : g_navButtons)
    {
        if (button)
            InvalidateRect(button, nullptr, TRUE);
    }
    InvalidateRect(g_inspectorContextButton, nullptr, TRUE);
    InvalidateRect(g_networkNodesTab, nullptr, TRUE);
    InvalidateRect(g_networkRoadsTab, nullptr, TRUE);
    InvalidateRect(g_networkDiagnosticsTab, nullptr, TRUE);
    InvalidateRect(g_nodeListViewButton, nullptr, TRUE);
    InvalidateRect(g_nodeAddViewButton, nullptr, TRUE);
    InvalidateRect(g_roadListViewButton, nullptr, TRUE);
    InvalidateRect(g_roadAddViewButton, nullptr, TRUE);
    InvalidateRect(g_orderListViewButton, nullptr, TRUE);
    InvalidateRect(g_orderAddViewButton, nullptr, TRUE);
    InvalidateRect(g_dispatchPlanViewButton, nullptr, TRUE);
    InvalidateRect(g_dispatchExecuteViewButton, nullptr, TRUE);
    InvalidateRect(g_dispatchHistoryViewButton, nullptr, TRUE);
    if (g_canvas)
        InvalidateRect(g_canvas, nullptr, TRUE);
    InvalidateRect(hwnd, nullptr, TRUE);
}

void applyUiLayout(HWND hwnd)
{
    RECT client = {};
    GetClientRect(hwnd, &client);
    const UiLayout::LayoutRects layout =
        UiLayout::calculateLayout(client.right, client.bottom, g_shellState.logExpanded);

    for (int i = 0; i < 6; ++i)
    {
        if (g_navButtons[i])
        {
            MoveWindow(g_navButtons[i], 8, layout.navigation.y + 12 + i * 44,
                       layout.navigation.width - 16, 36, TRUE);
        }
    }

    MoveWindow(g_inspectorContextButton, layout.inspector.x + 8, layout.inspector.y + 8,
               layout.inspector.width - 16, 28, TRUE);
    MoveWindow(g_inspectorTitle, layout.inspector.x + 12, layout.inspector.y + 44,
               layout.inspector.width - 24, 24, TRUE);

    const int pageTop = layout.inspector.y + 76;
    const int pageHeight = std::max(1, layout.inspector.height - 88);
    MoveWindow(g_inspectorText, layout.inspector.x + 12, pageTop,
               layout.inspector.width - 24, pageHeight, TRUE);

    const int networkTabWidth = (layout.inspector.width - 32) / 3;
    MoveWindow(g_networkNodesTab, layout.inspector.x + 8, pageTop, networkTabWidth, 26, TRUE);
    MoveWindow(g_networkRoadsTab, layout.inspector.x + 12 + networkTabWidth, pageTop,
               networkTabWidth, 26, TRUE);
    MoveWindow(g_networkDiagnosticsTab, layout.inspector.x + 16 + networkTabWidth * 2, pageTop,
               networkTabWidth, 26, TRUE);

    const int nodeModeTop = pageTop + 32;
    const int nodeModeWidth = (layout.inspector.width - 24) / 2;
    MoveWindow(g_nodeListViewButton, layout.inspector.x + 8, nodeModeTop, nodeModeWidth, 28, TRUE);
    MoveWindow(g_nodeAddViewButton, layout.inspector.x + 16 + nodeModeWidth, nodeModeTop,
               nodeModeWidth, 28, TRUE);

    const int nodePageTop = pageTop + 68;
    const int nodePageWidth = layout.inspector.width - 20;
    MoveWindow(g_nodeList, layout.inspector.x + 10, nodePageTop, nodePageWidth, 210, TRUE);
    MoveWindow(g_nodeDetails, layout.inspector.x + 10, nodePageTop + 218, nodePageWidth, 176,
               TRUE);
    MoveWindow(g_nodeDeleteButton, layout.inspector.x + 10, nodePageTop + 400, nodePageWidth, 28,
               TRUE);

    for (int i = 0; i < 5; ++i)
    {
        MoveWindow(g_nodeFormLabels[i], layout.inspector.x + 10, nodePageTop + 3 + i * 36, 90, 22,
                   TRUE);
        MoveWindow(g_nodeFormInputs[i], layout.inspector.x + 106, nodePageTop + i * 36,
                   nodePageWidth - 96, i == 2 ? 130 : 24, TRUE);
    }
    MoveWindow(g_nodeAddButton, layout.inspector.x + 10, nodePageTop + 188, nodePageWidth, 30,
               TRUE);
    MoveWindow(g_nodeFormMessage, layout.inspector.x + 10, nodePageTop + 224, nodePageWidth, 42,
               TRUE);

    MoveWindow(g_roadListViewButton, layout.inspector.x + 8, nodeModeTop, nodeModeWidth, 28,
               TRUE);
    MoveWindow(g_roadAddViewButton, layout.inspector.x + 16 + nodeModeWidth, nodeModeTop,
               nodeModeWidth, 28, TRUE);
    MoveWindow(g_roadList, layout.inspector.x + 10, nodePageTop, nodePageWidth, 210, TRUE);
    MoveWindow(g_roadDetails, layout.inspector.x + 10, nodePageTop + 218, nodePageWidth, 176,
               TRUE);
    MoveWindow(g_roadDeleteButton, layout.inspector.x + 10, nodePageTop + 400, nodePageWidth, 28,
               TRUE);

    for (int i = 0; i < 5; ++i)
    {
        MoveWindow(g_roadFormLabels[i], layout.inspector.x + 10, nodePageTop + 3 + i * 36, 90,
                   22, TRUE);
    }
    MoveWindow(g_roadFromCombo, layout.inspector.x + 106, nodePageTop, nodePageWidth - 96, 150,
               TRUE);
    MoveWindow(g_roadToCombo, layout.inspector.x + 106, nodePageTop + 36, nodePageWidth - 96,
               150, TRUE);
    for (int i = 0; i < 3; ++i)
    {
        MoveWindow(g_roadFormInputs[i], layout.inspector.x + 106, nodePageTop + 72 + i * 36,
                   nodePageWidth - 96, 24, TRUE);
    }
    MoveWindow(g_roadAddButton, layout.inspector.x + 10, nodePageTop + 188, nodePageWidth, 30,
               TRUE);
    MoveWindow(g_roadFormMessage, layout.inspector.x + 10, nodePageTop + 224, nodePageWidth, 42,
               TRUE);

    auto moveGroup = [&](int y) {
        MoveWindow(g_contextGroupLabel, layout.inspector.x + 12, y,
                   layout.inspector.width - 24, 16, TRUE);
    };
    auto moveButton = [&](int index, int column, int y) {
        MoveWindow(g_legacyButtons[index], layout.inspector.x + 12 + column * 159, y, 147, 28,
                   TRUE);
    };

    const bool networkPageContext =
        g_shellState.inspectorPage == UiLayout::InspectorPage::CONTEXT &&
        g_shellState.activeModule == UiLayout::Module::NETWORK;
    const bool diagnosticsPage =
        networkPageContext && g_shellState.networkPage == UiLayout::NetworkPage::DIAGNOSTICS;
    const bool routingPage =
        g_shellState.inspectorPage == UiLayout::InspectorPage::CONTEXT &&
        g_shellState.activeModule == UiLayout::Module::ROUTING;
    const bool dispatchPage =
        g_shellState.inspectorPage == UiLayout::InspectorPage::CONTEXT &&
        g_shellState.activeModule == UiLayout::Module::DISPATCH;
    const bool ordersPage =
        g_shellState.inspectorPage == UiLayout::InspectorPage::CONTEXT &&
        g_shellState.activeModule == UiLayout::Module::ORDERS;
    const bool trafficPage =
        g_shellState.inspectorPage == UiLayout::InspectorPage::CONTEXT &&
        g_shellState.activeModule == UiLayout::Module::TRAFFIC;

    if (diagnosticsPage)
    {
        const int diagnosticsTop = pageTop + 36;
        moveGroup(diagnosticsTop);
        moveButton(LEGACY_BUTTON_MATRIX, 0, diagnosticsTop + 24);
        moveButton(LEGACY_BUTTON_LIST, 1, diagnosticsTop + 24);
        const int outputTop = diagnosticsTop + 64;
        const int outputHeight =
            std::max(1, layout.inspector.y + layout.inspector.height - outputTop - 12);
        MoveWindow(g_diagnosticsOutput, layout.inspector.x + 10, outputTop,
                   layout.inspector.width - 20, outputHeight, TRUE);
    }
    else if (routingPage)
    {
        const int routingGroupTop = pageTop + 4;
        moveGroup(routingGroupTop);

        const int fieldTop = routingGroupTop + 24;
        MoveWindow(g_routingStartLabel, layout.inspector.x + 12, fieldTop + 3, 44, 22, TRUE);
        MoveWindow(g_routingEndLabel, layout.inspector.x + 12, fieldTop + 39, 44, 22, TRUE);
        MoveWindow(g_routingStartCombo, layout.inspector.x + 58, fieldTop,
                   layout.inspector.width - 70, 150, TRUE);
        MoveWindow(g_routingEndCombo, layout.inspector.x + 58, fieldTop + 36,
                   layout.inspector.width - 70, 150, TRUE);
        MoveWindow(g_routingSwapButton, layout.inspector.x + 12, fieldTop + 76,
                   layout.inspector.width - 24, 28, TRUE);

        const int routingButtonTop = fieldTop + 114;
        moveButton(LEGACY_BUTTON_DISTANCE, 0, routingButtonTop);
        moveButton(LEGACY_BUTTON_COST, 1, routingButtonTop);
        moveButton(LEGACY_BUTTON_FASTEST, 0, routingButtonTop + 34);
        const int outputTop = routingButtonTop + 74;
        const int outputHeight =
            std::max(1, layout.inspector.y + layout.inspector.height - outputTop - 12);
        MoveWindow(g_routingOutput, layout.inspector.x + 10, outputTop,
                   layout.inspector.width - 20, outputHeight, TRUE);
    }
    else if (dispatchPage)
    {
        const int dispatchTabWidth = (layout.inspector.width - 32) / 3;
        MoveWindow(g_dispatchPlanViewButton, layout.inspector.x + 8, nodeModeTop,
                   dispatchTabWidth, 28, TRUE);
        MoveWindow(g_dispatchExecuteViewButton, layout.inspector.x + 12 + dispatchTabWidth,
                   nodeModeTop, dispatchTabWidth, 28, TRUE);
        MoveWindow(g_dispatchHistoryViewButton, layout.inspector.x + 16 + dispatchTabWidth * 2,
                   nodeModeTop, dispatchTabWidth, 28, TRUE);

        const int dispatchPageTop = pageTop + 68;
        const int dispatchPageWidth = layout.inspector.width - 20;
        MoveWindow(g_dispatchWarehouseLabel, layout.inspector.x + 10,
                   dispatchPageTop + 3, 90, 22, TRUE);
        MoveWindow(g_dispatchWarehouseCombo, layout.inspector.x + 106, dispatchPageTop,
                   dispatchPageWidth - 96, 150, TRUE);
        MoveWindow(g_dispatchPlanStatus, layout.inspector.x + 10, dispatchPageTop + 30,
                   dispatchPageWidth, 20, TRUE);

        const int planningButtonTop = dispatchPageTop + 54;
        moveButton(LEGACY_BUTTON_FULL_DISTANCE, 0, planningButtonTop);
        moveButton(LEGACY_BUTTON_FULL_COST, 1, planningButtonTop);
        moveButton(LEGACY_BUTTON_FULL_FASTEST, 0, planningButtonTop + 34);

        const int planOutputTop = planningButtonTop + 74;
        MoveWindow(g_dispatchPlanOutput, layout.inspector.x + 10, planOutputTop,
                   dispatchPageWidth,
                   std::max(1, layout.inspector.y + layout.inspector.height - planOutputTop - 12),
                   TRUE);

        MoveWindow(g_dispatchSummary, layout.inspector.x + 10, dispatchPageTop,
                   dispatchPageWidth, 80, TRUE);
        MoveWindow(g_dispatchSchedule, layout.inspector.x + 10, dispatchPageTop + 88,
                   dispatchPageWidth, 170, TRUE);
        MoveWindow(g_dispatchStopDetails, layout.inspector.x + 10, dispatchPageTop + 266,
                   dispatchPageWidth, 130, TRUE);
        moveButton(LEGACY_BUTTON_ADVANCE, 0, dispatchPageTop + 404);
        moveButton(LEGACY_BUTTON_RESET, 1, dispatchPageTop + 404);

        MoveWindow(g_routeHistoryList, layout.inspector.x + 10, dispatchPageTop,
                   dispatchPageWidth, 238, TRUE);
        MoveWindow(g_routeHistoryDetails, layout.inspector.x + 10, dispatchPageTop + 246,
                   dispatchPageWidth, 118, TRUE);
        MoveWindow(g_routeHistoryCompareButton, layout.inspector.x + 10, dispatchPageTop + 372,
                   dispatchPageWidth, 30, TRUE);
    }
    else if (ordersPage)
    {
        MoveWindow(g_orderListViewButton, layout.inspector.x + 8, nodeModeTop, nodeModeWidth, 28,
                   TRUE);
        MoveWindow(g_orderAddViewButton, layout.inspector.x + 16 + nodeModeWidth, nodeModeTop,
                   nodeModeWidth, 28, TRUE);

        const int orderPageTop = pageTop + 68;
        const int orderPageWidth = layout.inspector.width - 20;
        MoveWindow(g_orderList, layout.inspector.x + 10, orderPageTop, orderPageWidth, 190, TRUE);
        MoveWindow(g_orderDetails, layout.inspector.x + 10, orderPageTop + 198, orderPageWidth,
                   176, TRUE);

        for (int i = 0; i < 5; ++i)
        {
            MoveWindow(g_orderFormLabels[i], layout.inspector.x + 10,
                       orderPageTop + 3 + i * 36, 90, 22, TRUE);
        }
        MoveWindow(g_orderFormInputs[0], layout.inspector.x + 106, orderPageTop,
                   orderPageWidth - 96, 24, TRUE);
        MoveWindow(g_orderDestinationCombo, layout.inspector.x + 106, orderPageTop + 36,
                   orderPageWidth - 96, 150, TRUE);
        for (int i = 1; i < 4; ++i)
        {
            MoveWindow(g_orderFormInputs[i], layout.inspector.x + 106,
                       orderPageTop + 36 + i * 36, orderPageWidth - 96, 24, TRUE);
        }
        MoveWindow(g_orderStatusLabel, layout.inspector.x + 10, orderPageTop + 186,
                   orderPageWidth, 34, TRUE);
        MoveWindow(g_orderReplanCheck, layout.inspector.x + 10, orderPageTop + 222,
                   orderPageWidth, 22, TRUE);
        MoveWindow(g_orderAddButton, layout.inspector.x + 10, orderPageTop + 248,
                   orderPageWidth, 30, TRUE);
        MoveWindow(g_orderFormMessage, layout.inspector.x + 10, orderPageTop + 284,
                   orderPageWidth,
                   std::max(1, layout.inspector.y + layout.inspector.height -
                                  (orderPageTop + 284) - 12),
                   TRUE);
    }
    else if (trafficPage)
    {
        const int trafficTop = pageTop + 4;
        const int trafficWidth = layout.inspector.width - 20;
        MoveWindow(g_trafficDemoButton, layout.inspector.x + 10, trafficTop, 147, 28, TRUE);
        MoveWindow(g_trafficRestoreButton, layout.inspector.x + 171, trafficTop, 147, 28, TRUE);
        MoveWindow(g_trafficSummary, layout.inspector.x + 10, trafficTop + 36, trafficWidth, 76,
                   TRUE);
        MoveWindow(g_trafficList, layout.inspector.x + 10, trafficTop + 124, trafficWidth, 170,
                   TRUE);
        MoveWindow(g_trafficDetails, layout.inspector.x + 10, trafficTop + 302, trafficWidth, 140,
                   TRUE);
        MoveWindow(g_trafficAutoStatus, layout.inspector.x + 10, trafficTop + 448,
                   trafficWidth, 28, TRUE);
        moveButton(LEGACY_BUTTON_TRAFFIC, 0, trafficTop + 482);
        MoveWindow(g_trafficComparisonOutput, layout.inspector.x + 10, trafficTop + 512,
                   trafficWidth,
                   std::max(1, layout.inspector.y + layout.inspector.height -
                                  (trafficTop + 512) - 12),
                   TRUE);
    }

    MoveWindow(g_mapButtons[0], layout.canvasToolbar.x + 8, layout.canvasToolbar.y + 4, 78, 28,
               TRUE);
    MoveWindow(g_mapButtons[1], layout.canvasToolbar.x + 92, layout.canvasToolbar.y + 4, 78, 28,
               TRUE);
    MoveWindow(g_mapButtons[2], layout.canvasToolbar.x + 176, layout.canvasToolbar.y + 4, 92, 28,
               TRUE);
    MoveWindow(g_routeViewButtons[0], layout.canvasToolbar.x + 280,
               layout.canvasToolbar.y + 4, 58, 28, TRUE);
    MoveWindow(g_routeViewButtons[1], layout.canvasToolbar.x + 344,
               layout.canvasToolbar.y + 4, 64, 28, TRUE);
    MoveWindow(g_routeViewButtons[2], layout.canvasToolbar.x + 414,
               layout.canvasToolbar.y + 4, 52, 28, TRUE);
    MoveWindow(g_routeViewButtons[3], layout.canvasToolbar.x + 472,
               layout.canvasToolbar.y + 4, 56, 28, TRUE);
    MoveWindow(g_trafficReplanButton, layout.canvasToolbar.x + 532,
               layout.canvasToolbar.y + 4, 80, 28, TRUE);
    MoveWindow(g_noticeDismissButton, layout.topBar.width - 464,
               layout.topBar.y + 12, 58, 28, TRUE);
    MoveWindow(g_canvas, layout.canvas.x, layout.canvas.y, layout.canvas.width,
               layout.canvas.height, TRUE);
    MoveWindow(g_logToggleButton, layout.logHeader.x + 8, layout.logHeader.y + 3, 82, 24, TRUE);
    MoveWindow(g_clearOutputButton, layout.logHeader.x + layout.logHeader.width - 108,
               layout.logHeader.y + 3, 100, 24, TRUE);

    if (g_shellState.logExpanded)
    {
        ShowWindow(g_result, SW_SHOW);
        MoveWindow(g_result, layout.logContent.x + 8, layout.logContent.y,
                   layout.logContent.width - 16, layout.logContent.height, TRUE);
    }
    else
    {
        ShowWindow(g_result, SW_HIDE);
    }

    InvalidateRect(hwnd, nullptr, TRUE);
}

void trackNodeControl(HWND control)
{
    if (control)
        g_nodeControls.push_back(control);
}

bool nodeControlHasFocus()
{
    const HWND focused = GetFocus();
    return std::find(g_nodeControls.begin(), g_nodeControls.end(), focused) !=
           g_nodeControls.end();
}

const char* nodeTypeText(NodeType type)
{
    if (type == WAREHOUSE)
        return "WAREHOUSE";
    if (type == TRANSFER_STATION)
        return "TRANSFER_STATION";
    return "DELIVERY_POINT";
}

int countOutgoingEdges(const Node* node)
{
    int count = 0;
    if (!node)
        return count;

    for (const Edge* edge = node->firstEdge; edge; edge = edge->next)
        ++count;
    return count;
}

int countIncomingEdges(int nodeId)
{
    if (!g_graph)
        return 0;

    int count = 0;
    for (int i = 0; i < g_graph->getNodeCount(); ++i)
    {
        const Node* node = g_graph->getNodeAt(i);
        for (const Edge* edge = node->firstEdge; edge; edge = edge->next)
        {
            if (edge->to == nodeId)
                ++count;
        }
    }
    return count;
}

int countReferencedOrders(int nodeId)
{
    if (!g_graph)
        return 0;

    int count = 0;
    for (const Order& order : g_graph->getOrdersSnapshot())
    {
        if (order.destinationId == nodeId)
            ++count;
    }
    return count;
}

void refreshNodeInspector()
{
    if (!g_nodeDetails || !g_nodeDeleteButton || !g_graph)
        return;

    const Node* node = g_graph->getNodeById(g_shellState.selectedNodeId);
    if (!node)
    {
        g_shellState.selectedNodeId = 0;
        SetWindowTextA(g_nodeDetails, "No node selected.");
        EnableWindow(g_nodeDeleteButton, FALSE);
        return;
    }

    std::ostringstream details;
    details << "ID: " << node->id << "\r\n";
    details << "Name: " << node->name << "\r\n";
    details << "Type: " << nodeTypeText(node->type) << "\r\n";
    details << std::fixed << std::setprecision(1);
    details << "Position: (" << node->x << ", " << node->y << ")\r\n\r\n";
    details << "Outgoing roads: " << countOutgoingEdges(node) << "\r\n";
    details << "Incoming roads: " << countIncomingEdges(node->id) << "\r\n";
    details << "Referenced orders: " << countReferencedOrders(node->id);

    SetWindowTextA(g_nodeDetails, details.str().c_str());
    EnableWindow(g_nodeDeleteButton, TRUE);
}

void refreshNodeList()
{
    if (!g_nodeList || !g_graph)
        return;

    const int previousSelection = g_shellState.selectedNodeId;
    SendMessageA(g_nodeList, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(g_nodeList);

    std::vector<const Node*> nodes;
    nodes.reserve(static_cast<size_t>(g_graph->getNodeCount()));
    for (int i = 0; i < g_graph->getNodeCount(); ++i)
        nodes.push_back(g_graph->getNodeAt(i));

    std::sort(nodes.begin(), nodes.end(),
              [](const Node* left, const Node* right) { return left->id < right->id; });

    int selectedRow = -1;
    for (size_t i = 0; i < nodes.size(); ++i)
    {
        const Node* node = nodes[i];
        const std::string idText = std::to_string(node->id);
        LVITEMA item = {};
        item.mask = LVIF_TEXT | LVIF_PARAM;
        item.iItem = static_cast<int>(i);
        item.pszText = const_cast<char*>(idText.c_str());
        item.lParam = node->id;
        const int row = ListView_InsertItem(g_nodeList, &item);
        ListView_SetItemText(g_nodeList, row, 1, const_cast<char*>(node->name.c_str()));
        ListView_SetItemText(g_nodeList, row, 2, const_cast<char*>(nodeTypeText(node->type)));

        if (node->id == previousSelection)
            selectedRow = row;
    }

    if (selectedRow < 0)
        g_shellState.selectedNodeId = 0;
    else
    {
        ListView_SetItemState(g_nodeList, selectedRow, LVIS_SELECTED | LVIS_FOCUSED,
                              LVIS_SELECTED | LVIS_FOCUSED);
        ListView_EnsureVisible(g_nodeList, selectedRow, FALSE);
        g_shellState.selectedNodeId = previousSelection;
    }

    SendMessageA(g_nodeList, WM_SETREDRAW, TRUE, 0);
    if (selectedRow >= 0)
        g_shellState.selectedNodeId = previousSelection;
    InvalidateRect(g_nodeList, nullptr, TRUE);
    refreshNodeInspector();
}

struct RoadListItem
{
    int from = 0;
    int to = 0;
    double baseTime = 0.0;
    double time = 0.0;
    double distance = 0.0;
    double cost = 0.0;
    bool congested = false;
};

std::vector<RoadListItem> g_roadRows;

const char* roadStatusText(const Edge* edge)
{
    return edge && edge->trafficStatus == TRAFFIC_CONGESTED ? "Congested" : "Clear";
}

void refreshRoadInspector()
{
    if (!g_roadDetails || !g_roadDeleteButton || !g_graph)
        return;

    const Edge* edge =
        g_graph->findEdge(g_shellState.selectedRoadFrom, g_shellState.selectedRoadTo);
    if (!edge)
    {
        g_shellState.selectedRoadFrom = 0;
        g_shellState.selectedRoadTo = 0;
        SetWindowTextA(g_roadDetails, "No road selected.");
        EnableWindow(g_roadDeleteButton, FALSE);
        return;
    }

    const Node* fromNode = g_graph->getNodeById(edge->from);
    const Node* toNode = g_graph->getNodeById(edge->to);
    std::ostringstream details;
    details << "Road: " << edge->from << " -> " << edge->to << "\r\n";
    if (fromNode && toNode)
        details << "Route: " << fromNode->name << " -> " << toNode->name << "\r\n";
    details << "Status: " << roadStatusText(edge) << "\r\n\r\n";
    details << std::fixed << std::setprecision(2);
    details << "Current time: " << edge->time << "\r\n";
    details << "Base time: " << edge->baseTime << "\r\n";
    details << "Delay: " << std::max(0.0, edge->time - edge->baseTime) << "\r\n";
    details << "Distance: " << edge->distance << "\r\n";
    details << "Cost: " << edge->cost;

    SetWindowTextA(g_roadDetails, details.str().c_str());
    EnableWindow(g_roadDeleteButton, TRUE);
}

void refreshRoadList()
{
    if (!g_roadList || !g_graph)
        return;

    const int previousFrom = g_shellState.selectedRoadFrom;
    const int previousTo = g_shellState.selectedRoadTo;
    g_roadRows.clear();
    for (int i = 0; i < g_graph->getNodeCount(); ++i)
    {
        const Node* node = g_graph->getNodeAt(i);
        for (const Edge* edge = node->firstEdge; edge; edge = edge->next)
        {
            g_roadRows.push_back(
                {edge->from, edge->to, edge->baseTime, edge->time, edge->distance, edge->cost,
                 edge->trafficStatus == TRAFFIC_CONGESTED});
        }
    }
    std::sort(g_roadRows.begin(), g_roadRows.end(),
              [](const RoadListItem& left, const RoadListItem& right) {
                  if (left.from != right.from)
                      return left.from < right.from;
                  return left.to < right.to;
              });

    SendMessageA(g_roadList, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(g_roadList);
    int selectedRow = -1;
    for (size_t i = 0; i < g_roadRows.size(); ++i)
    {
        const RoadListItem& road = g_roadRows[i];
        const std::string routeText = std::to_string(road.from) + " -> " +
                                      std::to_string(road.to);
        std::ostringstream distanceText;
        distanceText << std::fixed << std::setprecision(1) << road.distance;
        std::ostringstream timeText;
        timeText << std::fixed << std::setprecision(1) << road.time;

        LVITEMA item = {};
        item.mask = LVIF_TEXT | LVIF_PARAM;
        item.iItem = static_cast<int>(i);
        item.pszText = const_cast<char*>(routeText.c_str());
        item.lParam = static_cast<LPARAM>(i);
        const int row = ListView_InsertItem(g_roadList, &item);
        ListView_SetItemText(g_roadList, row, 1, const_cast<char*>(distanceText.str().c_str()));
        ListView_SetItemText(g_roadList, row, 2, const_cast<char*>(timeText.str().c_str()));
        ListView_SetItemText(g_roadList, row, 3,
                             const_cast<char*>(road.congested ? "Congested" : "Clear"));
        if (road.from == previousFrom && road.to == previousTo)
            selectedRow = row;
    }

    if (selectedRow < 0)
    {
        g_shellState.selectedRoadFrom = 0;
        g_shellState.selectedRoadTo = 0;
    }
    else
    {
        ListView_SetItemState(g_roadList, selectedRow, LVIS_SELECTED | LVIS_FOCUSED,
                              LVIS_SELECTED | LVIS_FOCUSED);
        ListView_EnsureVisible(g_roadList, selectedRow, FALSE);
        g_shellState.selectedRoadFrom = previousFrom;
        g_shellState.selectedRoadTo = previousTo;
    }
    SendMessageA(g_roadList, WM_SETREDRAW, TRUE, 0);
    if (selectedRow >= 0)
    {
        g_shellState.selectedRoadFrom = previousFrom;
        g_shellState.selectedRoadTo = previousTo;
    }
    InvalidateRect(g_roadList, nullptr, TRUE);
    refreshRoadInspector();
}

int comboNodeId(HWND combo)
{
    const LRESULT selection = SendMessageA(combo, CB_GETCURSEL, 0, 0);
    if (selection == CB_ERR)
        return 0;
    return static_cast<int>(SendMessageA(combo, CB_GETITEMDATA, selection, 0));
}

void selectComboNodeId(HWND combo, int nodeId)
{
    const LRESULT count = SendMessageA(combo, CB_GETCOUNT, 0, 0);
    for (LRESULT i = 0; i < count; ++i)
    {
        if (static_cast<int>(SendMessageA(combo, CB_GETITEMDATA, i, 0)) == nodeId)
        {
            SendMessageA(combo, CB_SETCURSEL, i, 0);
            return;
        }
    }
}

void refreshRoadNodeCombos()
{
    if (!g_roadFromCombo || !g_roadToCombo || !g_graph)
        return;

    const int previousFrom = comboNodeId(g_roadFromCombo);
    const int previousTo = comboNodeId(g_roadToCombo);
    std::vector<const Node*> nodes;
    nodes.reserve(static_cast<size_t>(g_graph->getNodeCount()));
    for (int i = 0; i < g_graph->getNodeCount(); ++i)
        nodes.push_back(g_graph->getNodeAt(i));
    std::sort(nodes.begin(), nodes.end(),
              [](const Node* left, const Node* right) { return left->id < right->id; });

    SendMessageA(g_roadFromCombo, CB_RESETCONTENT, 0, 0);
    SendMessageA(g_roadToCombo, CB_RESETCONTENT, 0, 0);
    for (const Node* node : nodes)
    {
        std::string text = std::to_string(node->id) + " - " + node->name;
        const LRESULT fromIndex =
            SendMessageA(g_roadFromCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(text.c_str()));
        const LRESULT toIndex =
            SendMessageA(g_roadToCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(text.c_str()));
        SendMessageA(g_roadFromCombo, CB_SETITEMDATA, fromIndex, node->id);
        SendMessageA(g_roadToCombo, CB_SETITEMDATA, toIndex, node->id);
    }

    if (previousFrom != 0)
        selectComboNodeId(g_roadFromCombo, previousFrom);
    else if (SendMessageA(g_roadFromCombo, CB_GETCOUNT, 0, 0) > 0)
        SendMessageA(g_roadFromCombo, CB_SETCURSEL, 0, 0);

    if (previousTo != 0)
        selectComboNodeId(g_roadToCombo, previousTo);
    else if (SendMessageA(g_roadToCombo, CB_GETCOUNT, 0, 0) > 1)
        SendMessageA(g_roadToCombo, CB_SETCURSEL, 1, 0);
    else if (SendMessageA(g_roadToCombo, CB_GETCOUNT, 0, 0) > 0)
        SendMessageA(g_roadToCombo, CB_SETCURSEL, 0, 0);
}

void trackRoadControl(HWND control)
{
    if (control)
        g_roadControls.push_back(control);
}

bool roadControlHasFocus()
{
    const HWND focused = GetFocus();
    return std::find(g_roadControls.begin(), g_roadControls.end(), focused) !=
           g_roadControls.end();
}

bool executeAddRoadCommand(HWND hwnd, int from, int to, double time, double distance,
                           double cost, std::string& output)
{
    const bool roadExistedBefore = g_graph->findEdge(from, to) != nullptr;
    const bool executionWasActive = g_graph->getVehicleExecutionState().active;
    output = captureOutput([&] { g_graph->addEdge(from, to, time, distance, cost); });
    if (output.empty())
        output = "Road added. (No error was reported.)";

    const bool roadExistsAfter = g_graph->findEdge(from, to) != nullptr;
    const bool added = !roadExistedBefore && roadExistsAfter;
    if (added)
    {
        g_highlightedRoadFrom = from;
        g_highlightedRoadTo = to;
        output += "\nNew road is highlighted in blue until the next operation.";
        g_shellState.selectedRoadFrom = from;
        g_shellState.selectedRoadTo = to;
        g_shellState.roadView = UiLayout::RoadView::LIST;
    }
    clearGuiPlanContext(output, added, executionWasActive);

    refreshRoadNodeCombos();
    refreshRoadList();
    updateContextPanelVisibility(hwnd);
    refreshShellState(hwnd);
    return added;
}

bool executeDeleteRoadCommand(HWND hwnd, int from, int to, std::string& output)
{
    const bool roadExistedBefore = g_graph->findEdge(from, to) != nullptr;
    const bool executionWasActive = g_graph->getVehicleExecutionState().active;
    output = captureOutput([&] { g_graph->deleteEdge(from, to); });
    const bool roadExistsAfter = g_graph->findEdge(from, to) != nullptr;
    const bool deleted = roadExistedBefore && !roadExistsAfter;
    if (deleted)
    {
        clearGuiPlanContext(output, true, executionWasActive);
        if (g_shellState.selectedRoadFrom == from && g_shellState.selectedRoadTo == to)
        {
            g_shellState.selectedRoadFrom = 0;
            g_shellState.selectedRoadTo = 0;
        }
    }

    refreshRoadList();
    updateContextPanelVisibility(hwnd);
    refreshShellState(hwnd);
    return deleted;
}

void showNetworkRoadView(HWND hwnd, UiLayout::RoadView view)
{
    g_shellState.roadView = view;
    updateContextPanelVisibility(hwnd);
    if (view == UiLayout::RoadView::LIST)
        refreshRoadList();
    else
        refreshRoadNodeCombos();
    applyUiLayout(hwnd);
    refreshShellState(hwnd);
}

void trackRoutingControl(HWND control)
{
    if (control)
        g_routingControls.push_back(control);
}

bool routingControlHasFocus()
{
    const HWND focused = GetFocus();
    return std::find(g_routingControls.begin(), g_routingControls.end(), focused) !=
           g_routingControls.end();
}

void refreshRoutingNodeCombos()
{
    if (!g_routingStartCombo || !g_routingEndCombo || !g_graph)
        return;

    const int previousStart = comboNodeId(g_routingStartCombo);
    const int previousEnd = comboNodeId(g_routingEndCombo);
    std::vector<const Node*> nodes;
    nodes.reserve(static_cast<size_t>(g_graph->getNodeCount()));
    for (int i = 0; i < g_graph->getNodeCount(); ++i)
        nodes.push_back(g_graph->getNodeAt(i));
    std::sort(nodes.begin(), nodes.end(),
              [](const Node* left, const Node* right) { return left->id < right->id; });

    SendMessageA(g_routingStartCombo, CB_RESETCONTENT, 0, 0);
    SendMessageA(g_routingEndCombo, CB_RESETCONTENT, 0, 0);
    for (const Node* node : nodes)
    {
        std::string text = std::to_string(node->id) + " - " + node->name;
        const LRESULT startIndex =
            SendMessageA(g_routingStartCombo, CB_ADDSTRING, 0,
                         reinterpret_cast<LPARAM>(text.c_str()));
        const LRESULT endIndex =
            SendMessageA(g_routingEndCombo, CB_ADDSTRING, 0,
                         reinterpret_cast<LPARAM>(text.c_str()));
        SendMessageA(g_routingStartCombo, CB_SETITEMDATA, startIndex, node->id);
        SendMessageA(g_routingEndCombo, CB_SETITEMDATA, endIndex, node->id);
    }

    const int startToSelect = previousStart != 0 ? previousStart : g_lastStartId;
    const int endToSelect = previousEnd != 0 ? previousEnd : g_lastEndId;
    if (startToSelect != 0)
        selectComboNodeId(g_routingStartCombo, startToSelect);
    else if (SendMessageA(g_routingStartCombo, CB_GETCOUNT, 0, 0) > 0)
        SendMessageA(g_routingStartCombo, CB_SETCURSEL, 0, 0);

    if (endToSelect != 0)
        selectComboNodeId(g_routingEndCombo, endToSelect);
    else if (SendMessageA(g_routingEndCombo, CB_GETCOUNT, 0, 0) > 1)
        SendMessageA(g_routingEndCombo, CB_SETCURSEL, 1, 0);
    else if (SendMessageA(g_routingEndCombo, CB_GETCOUNT, 0, 0) > 0)
        SendMessageA(g_routingEndCombo, CB_SETCURSEL, 0, 0);
}

void refreshRoutingControlState()
{
    if (!g_graph || g_legacyButtons.size() < 11)
        return;

    const BOOL canQuery =
        GuiState::canRunPointToPointQuery(g_graph->getVehicleExecutionState().active) ? TRUE
                                                                                     : FALSE;
    EnableWindow(g_legacyButtons[LEGACY_BUTTON_DISTANCE], canQuery);
    EnableWindow(g_legacyButtons[LEGACY_BUTTON_COST], canQuery);
    EnableWindow(g_legacyButtons[LEGACY_BUTTON_FASTEST], canQuery);
}

std::vector<Order> g_orderRows;

void refreshOrderInspector()
{
    if (!g_orderDetails || !g_graph)
        return;

    const auto iterator =
        std::find_if(g_orderRows.begin(), g_orderRows.end(),
                     [](const Order& order) {
                         return order.id == g_shellState.selectedOrderId;
                     });
    if (iterator == g_orderRows.end())
    {
        g_shellState.selectedOrderId = 0;
        SetWindowTextA(g_orderDetails, "No order selected.");
        return;
    }

    const Order& order = *iterator;
    const Node* destination = g_graph->getNodeById(order.destinationId);
    std::ostringstream details;
    details << "Order ID: " << order.id << "\r\n";
    details << "Destination: " << order.destinationId;
    if (destination)
        details << " - " << destination->name;
    details << "\r\n";
    details << std::fixed << std::setprecision(2);
    details << "Quantity: " << order.quantity << "\r\n";
    details << "Earliest: " << formatClockTime(order.earliestTime) << "\r\n";
    details << "Latest: " << formatClockTime(order.latestTime) << "\r\n";
    details << "Urgent: " << (order.urgent ? "Yes" : "No") << "\r\n";
    details << "Route status: "
            << GuiState::orderRouteStatusText(order, g_graph->getLastDeliveryRoute())
            << "\r\n";
    details << "Delivered: " << (order.delivered ? "Yes" : "No");
    SetWindowTextA(g_orderDetails, details.str().c_str());
}

void refreshOrderList()
{
    if (!g_orderList || !g_graph)
        return;

    const int previousSelection = g_shellState.selectedOrderId;
    g_orderRows = g_graph->getOrdersSnapshot();
    std::sort(g_orderRows.begin(), g_orderRows.end(),
              [](const Order& left, const Order& right) { return left.id < right.id; });

    SendMessageA(g_orderList, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(g_orderList);
    int selectedRow = -1;
    for (size_t i = 0; i < g_orderRows.size(); ++i)
    {
        const Order& order = g_orderRows[i];
        const std::string idText = std::to_string(order.id);
        const std::string destinationText = std::to_string(order.destinationId);
        LVITEMA item = {};
        item.mask = LVIF_TEXT | LVIF_PARAM;
        item.iItem = static_cast<int>(i);
        item.pszText = const_cast<char*>(idText.c_str());
        item.lParam = static_cast<LPARAM>(i);
        const int row = ListView_InsertItem(g_orderList, &item);
        ListView_SetItemText(g_orderList, row, 1,
                             const_cast<char*>(destinationText.c_str()));
        ListView_SetItemText(g_orderList, row, 2,
                             const_cast<char*>(order.urgent ? "URGENT" : "Normal"));
        ListView_SetItemText(g_orderList, row, 3,
                             const_cast<char*>(GuiState::orderRouteStatusText(
                                 order, g_graph->getLastDeliveryRoute())));
        if (order.id == previousSelection)
            selectedRow = row;
    }

    if (selectedRow < 0)
        g_shellState.selectedOrderId = 0;
    else
    {
        ListView_SetItemState(g_orderList, selectedRow, LVIS_SELECTED | LVIS_FOCUSED,
                              LVIS_SELECTED | LVIS_FOCUSED);
        ListView_EnsureVisible(g_orderList, selectedRow, FALSE);
        g_shellState.selectedOrderId = previousSelection;
    }
    SendMessageA(g_orderList, WM_SETREDRAW, TRUE, 0);
    if (selectedRow >= 0)
        g_shellState.selectedOrderId = previousSelection;
    InvalidateRect(g_orderList, nullptr, TRUE);
    refreshOrderInspector();
}

void refreshOrderDestinationCombo()
{
    if (!g_orderDestinationCombo || !g_graph)
        return;

    const int previousDestination = comboNodeId(g_orderDestinationCombo);
    std::vector<const Node*> destinations;
    for (int i = 0; i < g_graph->getNodeCount(); ++i)
    {
        const Node* node = g_graph->getNodeAt(i);
        if (node->type == DELIVERY_POINT)
            destinations.push_back(node);
    }
    std::sort(destinations.begin(), destinations.end(),
              [](const Node* left, const Node* right) { return left->id < right->id; });

    SendMessageA(g_orderDestinationCombo, CB_RESETCONTENT, 0, 0);
    for (const Node* node : destinations)
    {
        std::string text = std::to_string(node->id) + " - " + node->name;
        const LRESULT index =
            SendMessageA(g_orderDestinationCombo, CB_ADDSTRING, 0,
                         reinterpret_cast<LPARAM>(text.c_str()));
        SendMessageA(g_orderDestinationCombo, CB_SETITEMDATA, index, node->id);
    }

    if (previousDestination != 0)
        selectComboNodeId(g_orderDestinationCombo, previousDestination);
    else if (SendMessageA(g_orderDestinationCombo, CB_GETCOUNT, 0, 0) > 0)
        SendMessageA(g_orderDestinationCombo, CB_SETCURSEL, 0, 0);
}

int suggestedNextOrderId()
{
    int nextId = 1;
    for (const Order& order : g_orderRows)
        nextId = std::max(nextId, order.id + 1);
    return nextId;
}

void trackOrderControl(HWND control)
{
    if (control)
        g_orderControls.push_back(control);
}

bool orderControlHasFocus()
{
    const HWND focused = GetFocus();
    return std::find(g_orderControls.begin(), g_orderControls.end(), focused) !=
           g_orderControls.end();
}

bool executeUrgentOrderTransaction(HWND hwnd, int id, int destinationId, double quantity,
                                   double earliestTime, double latestTime, bool requestReplan,
                                   std::string& output)
{
    const bool vehicleActive = g_graph->getVehicleExecutionState().active;
    if (!vehicleActive || !requestReplan)
    {
        bool added = false;
        output = captureOutput([&] {
            added = g_graph->addPendingUrgentOrder(id, destinationId, quantity, earliestTime,
                                                   latestTime);
        });
        if (added)
        {
            output += vehicleActive
                          ? "\nThe urgent order was added only to the order list; "
                            "the active route was not changed."
                          : "\nThe urgent order was added to the pending order list.";
            if (!vehicleActive)
            {
                g_lastPlanMode = LastPlanMode::NONE;
                g_lastStartId = 0;
                g_lastEndId = 0;
                g_lastWarehouseId = 0;
                g_lastStrategy = ROUTE_WEIGHT_DISTANCE;
                g_trafficComparison = TrafficComparisonSnapshot();
                g_pendingTrafficImpact = PendingTrafficImpact();
                g_routeViewMode = RouteViewMode::PLAN;
                clearRouteNotice();
            }
            g_shellState.selectedOrderId = id;
            g_shellState.orderView = UiLayout::OrderView::LIST;
        }
        showResult(output);
        refreshOrderDestinationCombo();
        refreshOrderList();
        refreshTrafficView();
        refreshDispatchView();
        updateContextPanelVisibility(hwnd);
        refreshShellState(hwnd);
        return added;
    }

    if (!GuiState::canInsertUrgentOrder(g_lastPlanMode, vehicleActive, g_lastWarehouseId))
    {
        output =
            "The active vehicle state is not ready for urgent-order replanning. "
            "Clear 'Replan active route' to add the order without replanning.";
        if (g_orderFormMessage)
            SetWindowTextA(g_orderFormMessage, output.c_str());
        showResult(output);
        return false;
    }

    const DeliveryRouteResult routeBefore = g_graph->getLastDeliveryRoute();
    const TrafficRouteMetrics metricsBefore = calculateDisplayRouteMetrics(routeBefore);
    bool inserted = false;
    output = captureOutput([&] {
        inserted = g_graph->insertUrgentOrderAndReplan(
            id, destinationId, quantity, earliestTime, latestTime, g_lastWarehouseId,
            g_lastStrategy);
    });
    if (inserted)
    {
        const DeliveryRouteResult routeAfter = g_graph->getLastDeliveryRoute();
        const TrafficRouteMetrics metricsAfter = calculateDisplayRouteMetrics(routeAfter);
        g_pendingTrafficImpact = PendingTrafficImpact();
        setRouteComparisonSnapshot(routeBefore, routeAfter, metricsBefore, metricsAfter, 0, 0,
                                   "Urgent order replan comparison ready.",
                                   "Urgent order " + std::to_string(id) +
                                       " added at node " + std::to_string(destinationId) + ".",
                                   std::vector<std::pair<int, int>>{}, destinationId, false);
        appendRevisionForRoute("Urgent order " + std::to_string(id), routeAfter, true);
        const GuiState::RouteDifference& difference = g_trafficComparison.routeDifference;
        output += "\nRoute comparison: " + std::to_string(difference.addedEdges.size()) +
                  " added road(s), " + std::to_string(difference.removedEdges.size()) +
                  " removed road(s), " + std::to_string(difference.commonEdges.size()) +
                  " unchanged road(s).";
        g_lastPlanMode = LastPlanMode::FULL;
        g_shellState.selectedOrderId = id;
        g_shellState.orderView = UiLayout::OrderView::LIST;
    }
    else
    {
        appendRevisionForRoute("Urgent order " + std::to_string(id) + " failed",
                               g_graph->getLastDeliveryRoute(), false);
        output += "\nFailed attempt recorded in route history.";
    }
    showResult(output);
    refreshOrderDestinationCombo();
    refreshOrderList();
    refreshTrafficView();
    refreshDispatchView();
    updateContextPanelVisibility(hwnd);
    refreshShellState(hwnd);
    return inserted;
}

void showOrderView(HWND hwnd, UiLayout::OrderView view)
{
    g_shellState.orderView = view;
    if (view == UiLayout::OrderView::ADD_URGENT)
    {
        refreshOrderDestinationCombo();
        refreshOrderList();
        if (g_orderFormInputs[0] && GetWindowTextLengthA(g_orderFormInputs[0]) == 0)
            SetWindowTextA(g_orderFormInputs[0],
                           std::to_string(suggestedNextOrderId()).c_str());
    }
    else
    {
        refreshOrderList();
    }
    updateContextPanelVisibility(hwnd);
    applyUiLayout(hwnd);
    refreshShellState(hwnd);
}

std::vector<DeliveryOrderTiming> g_dispatchScheduleRows;

void trackDispatchControl(HWND control)
{
    if (control)
        g_dispatchControls.push_back(control);
}

bool dispatchControlHasFocus()
{
    const HWND focused = GetFocus();
    return std::find(g_dispatchControls.begin(), g_dispatchControls.end(), focused) !=
           g_dispatchControls.end();
}

void showDispatchPlanResult(const std::string& text)
{
    if (!g_dispatchPlanOutput)
        return;

    SetWindowTextA(g_dispatchPlanOutput, formatOutput(text).c_str());
    SendMessageA(g_dispatchPlanOutput, EM_SETSEL, 0, 0);
    SendMessageA(g_dispatchPlanOutput, EM_SCROLLCARET, 0, 0);
    SendMessageA(g_dispatchPlanOutput, WM_VSCROLL, SB_TOP, 0);
    InvalidateRect(g_dispatchPlanOutput, nullptr, TRUE);
}

void refreshDispatchWarehouseCombo()
{
    if (!g_dispatchWarehouseCombo || !g_graph)
        return;

    const int previousWarehouse = comboNodeId(g_dispatchWarehouseCombo);
    std::vector<const Node*> warehouses;
    for (int i = 0; i < g_graph->getNodeCount(); ++i)
    {
        const Node* node = g_graph->getNodeAt(i);
        if (node->type == WAREHOUSE)
            warehouses.push_back(node);
    }
    std::sort(warehouses.begin(), warehouses.end(),
              [](const Node* left, const Node* right) { return left->id < right->id; });

    SendMessageA(g_dispatchWarehouseCombo, CB_RESETCONTENT, 0, 0);
    for (const Node* node : warehouses)
    {
        std::string text = std::to_string(node->id) + " - " + node->name;
        const LRESULT index =
            SendMessageA(g_dispatchWarehouseCombo, CB_ADDSTRING, 0,
                         reinterpret_cast<LPARAM>(text.c_str()));
        SendMessageA(g_dispatchWarehouseCombo, CB_SETITEMDATA, index, node->id);
    }

    const int warehouseToSelect =
        previousWarehouse != 0 ? previousWarehouse : g_lastWarehouseId;
    if (warehouseToSelect != 0)
        selectComboNodeId(g_dispatchWarehouseCombo, warehouseToSelect);
    else if (SendMessageA(g_dispatchWarehouseCombo, CB_GETCOUNT, 0, 0) > 0)
        SendMessageA(g_dispatchWarehouseCombo, CB_SETCURSEL, 0, 0);
}

const char* dispatchTimingStatusText(DeliveryTimingStatus status)
{
    if (status == EARLY)
        return "Early";
    if (status == LATE)
        return "Late";
    return "On time";
}

void refreshDispatchStopDetails()
{
    if (!g_dispatchStopDetails)
        return;

    if (g_dispatchScheduleRows.empty())
    {
        g_shellState.selectedDispatchStopIndex = 0;
        SetWindowTextA(g_dispatchStopDetails, "No delivery stop available.");
        return;
    }

    const int index = std::clamp(
        g_shellState.selectedDispatchStopIndex, 0,
        static_cast<int>(g_dispatchScheduleRows.size()) - 1);
    g_shellState.selectedDispatchStopIndex = index;
    const DeliveryOrderTiming& timing =
        g_dispatchScheduleRows[static_cast<size_t>(index)];
    std::ostringstream details;
    details << "Stop " << index + 1 << "\r\n";
    details << "Order: " << timing.orderId << "\r\n";
    details << "Destination: " << timing.destinationId << "\r\n";
    details << "Arrival: " << formatClockTime(timing.arrivalTime) << "\r\n";
    details << "Service: " << formatClockTime(timing.serviceStartTime) << "\r\n";
    details << "Window: " << formatClockTime(timing.earliestTime) << " - "
            << formatClockTime(timing.latestTime) << "\r\n";
    details << std::fixed << std::setprecision(2);
    details << "Wait: " << timing.waitTime << " h\r\n";
    details << "Penalty: " << timing.penalty << " h\r\n";
    details << "Urgent: " << (timing.urgent ? "Yes" : "No") << "\r\n";
    details << "Status: " << dispatchTimingStatusText(timing.status);
    SetWindowTextA(g_dispatchStopDetails, details.str().c_str());
}

void refreshDispatchSchedule()
{
    if (!g_dispatchSchedule || !g_graph)
        return;

    g_dispatchScheduleRows = g_graph->getLastDeliveryRoute().schedule;
    SendMessageA(g_dispatchSchedule, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(g_dispatchSchedule);
    int selectedRow = -1;
    for (size_t i = 0; i < g_dispatchScheduleRows.size(); ++i)
    {
        const DeliveryOrderTiming& timing = g_dispatchScheduleRows[i];
        const std::string stopText = std::to_string(i + 1);
        const std::string orderText = std::to_string(timing.orderId);
        const std::string destinationText = std::to_string(timing.destinationId);
        const std::string arrivalText = formatClockTime(timing.arrivalTime);

        LVITEMA item = {};
        item.mask = LVIF_TEXT | LVIF_PARAM;
        item.iItem = static_cast<int>(i);
        item.pszText = const_cast<char*>(stopText.c_str());
        item.lParam = static_cast<LPARAM>(i);
        const int row = ListView_InsertItem(g_dispatchSchedule, &item);
        ListView_SetItemText(g_dispatchSchedule, row, 1,
                             const_cast<char*>(orderText.c_str()));
        ListView_SetItemText(g_dispatchSchedule, row, 2,
                             const_cast<char*>(destinationText.c_str()));
        ListView_SetItemText(g_dispatchSchedule, row, 3,
                             const_cast<char*>(arrivalText.c_str()));
        ListView_SetItemText(g_dispatchSchedule, row, 4,
                             const_cast<char*>(
                                 dispatchTimingStatusText(timing.status)));
        if (static_cast<int>(i) == g_shellState.selectedDispatchStopIndex)
            selectedRow = row;
    }
    if (selectedRow >= 0)
    {
        ListView_SetItemState(g_dispatchSchedule, selectedRow,
                              LVIS_SELECTED | LVIS_FOCUSED,
                              LVIS_SELECTED | LVIS_FOCUSED);
        ListView_EnsureVisible(g_dispatchSchedule, selectedRow, FALSE);
    }
    SendMessageA(g_dispatchSchedule, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(g_dispatchSchedule, nullptr, TRUE);
    refreshDispatchStopDetails();
}

void refreshDispatchSummary()
{
    if (!g_dispatchSummary || !g_graph)
        return;

    const VehicleExecutionState& execution = g_graph->getVehicleExecutionState();
    std::ostringstream summary;
    summary << "Vehicle: "
            << (execution.active ? "Running" : "Idle") << "\r\n";
    summary << "Current node: " << execution.currentNodeId << "\r\n";
    summary << "Time: " << formatClockTime(execution.currentTime) << "\r\n";
    summary << std::fixed << std::setprecision(2);
    summary << "Load: " << execution.currentLoad << "/" << g_graph->getVehicleCapacity()
            << "\r\n";
    summary << "Delivered: " << execution.deliveredOrderCount << "/"
            << execution.totalOrderCount;
    const int unscheduledCount =
        std::max(0, g_graph->getOrderCount() - execution.totalOrderCount);
    if (unscheduledCount > 0)
        summary << " | Pending: " << unscheduledCount;
    summary << "\r\n";
    if (execution.active && execution.nextVisitIndex >= 0 &&
        execution.nextVisitIndex <
            static_cast<int>(g_graph->getLastDeliveryRoute().visitOrder.size()))
    {
        summary << "Next: "
                << g_graph->getLastDeliveryRoute()
                       .visitOrder[static_cast<size_t>(execution.nextVisitIndex)];
    }
    else
    {
        summary << "Next: -";
    }
    SetWindowTextA(g_dispatchSummary, summary.str().c_str());
}

void refreshRouteHistoryDetails()
{
    if (!g_routeHistoryDetails)
        return;

    if (g_selectedRouteHistoryIndex < 0 ||
        g_selectedRouteHistoryIndex >= static_cast<int>(g_routeHistory.size()))
    {
        SetWindowTextA(g_routeHistoryDetails, "No route revision selected.");
        return;
    }

    const GuiState::RouteRevision& revision =
        g_routeHistory[static_cast<size_t>(g_selectedRouteHistoryIndex)];
    std::ostringstream details;
    details << "v" << revision.version << " | " << revision.trigger << "\r\n";
    details << "Result: " << (revision.success ? "Success" : "Failed") << "\r\n";
    details << std::fixed << std::setprecision(2);
    details << "Distance: " << revision.distance << " | Cost: " << revision.cost
            << " | Time: " << revision.time << " min\r\n";
    details << "Stops: " << revision.route.visitOrder.size()
            << " | Path nodes: " << revision.route.path.size() << "\r\n";
    details << "Departure: " << formatClockTime(revision.route.departureTime)
            << " | Completion: " << formatClockTime(revision.route.completionTime) << "\r\n";
    details << "Path: ";
    for (size_t i = 0; i < revision.route.path.size(); ++i)
    {
        if (i > 0)
            details << " -> ";
        details << revision.route.path[i];
    }
    SetWindowTextA(g_routeHistoryDetails, details.str().c_str());
}

void refreshRouteHistoryView()
{
    if (!g_routeHistoryList)
        return;

    SendMessageA(g_routeHistoryList, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(g_routeHistoryList);
    for (size_t i = 0; i < g_routeHistory.size(); ++i)
    {
        const GuiState::RouteRevision& revision = g_routeHistory[i];
        const std::string versionText = "v" + std::to_string(revision.version);
        LVITEMA item = {};
        item.mask = LVIF_TEXT | LVIF_PARAM;
        item.iItem = static_cast<int>(i);
        item.pszText = const_cast<char*>(versionText.c_str());
        item.lParam = static_cast<LPARAM>(i);
        const int row = ListView_InsertItem(g_routeHistoryList, &item);
        ListView_SetItemText(g_routeHistoryList, row, 1,
                             const_cast<char*>(revision.trigger.c_str()));
        ListView_SetItemText(g_routeHistoryList, row, 2,
                             const_cast<char*>(revision.success ? "Success" : "Failed"));
    }

    if (g_routeHistory.empty())
    {
        g_selectedRouteHistoryIndex = -1;
    }
    else
    {
        if (g_selectedRouteHistoryIndex < 0 ||
            g_selectedRouteHistoryIndex >= static_cast<int>(g_routeHistory.size()))
        {
            g_selectedRouteHistoryIndex = static_cast<int>(g_routeHistory.size()) - 1;
        }
        ListView_SetItemState(g_routeHistoryList, g_selectedRouteHistoryIndex,
                              LVIS_SELECTED | LVIS_FOCUSED,
                              LVIS_SELECTED | LVIS_FOCUSED);
        ListView_EnsureVisible(g_routeHistoryList, g_selectedRouteHistoryIndex, FALSE);

        if (g_routeHistory.size() >= 2)
        {
            ListView_SetCheckState(g_routeHistoryList,
                                   static_cast<int>(g_routeHistory.size()) - 2, TRUE);
            ListView_SetCheckState(g_routeHistoryList,
                                   static_cast<int>(g_routeHistory.size()) - 1, TRUE);
        }
        else
        {
            ListView_SetCheckState(g_routeHistoryList, 0, TRUE);
        }
    }
    SendMessageA(g_routeHistoryList, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(g_routeHistoryList, nullptr, TRUE);
    refreshRouteHistoryDetails();
}

void compareCheckedRouteHistory()
{
    int firstIndex = -1;
    int secondIndex = -1;
    for (size_t i = 0; i < g_routeHistory.size(); ++i)
    {
        if (!ListView_GetCheckState(g_routeHistoryList, static_cast<int>(i)))
            continue;

        if (firstIndex < 0)
            firstIndex = static_cast<int>(i);
        else if (secondIndex < 0)
            secondIndex = static_cast<int>(i);
        else
        {
            showResult("Check exactly two route revisions before comparing.");
            return;
        }
    }

    if (firstIndex < 0 || secondIndex < 0)
    {
        showResult("Check exactly two route revisions before comparing.");
        return;
    }

    if (firstIndex > secondIndex)
        std::swap(firstIndex, secondIndex);
    const GuiState::RouteRevision& before =
        g_routeHistory[static_cast<size_t>(firstIndex)];
    const GuiState::RouteRevision& after =
        g_routeHistory[static_cast<size_t>(secondIndex)];

    TrafficRouteMetrics beforeMetrics;
    beforeMetrics.distance = before.distance;
    beforeMetrics.cost = before.cost;
    beforeMetrics.time = before.time;
    TrafficRouteMetrics afterMetrics;
    afterMetrics.distance = after.distance;
    afterMetrics.cost = after.cost;
    afterMetrics.time = after.time;

    const std::string comparisonLabel =
        "History compare: v" + std::to_string(before.version) + " -> v" +
        std::to_string(after.version);
    setRouteComparisonSnapshot(
        before.route, after.route, beforeMetrics, afterMetrics, 0, 0, comparisonLabel,
        "Selected route history comparison.", std::vector<std::pair<int, int>>{}, 0, false);
    setRouteNotice(RouteNoticeKind::INFO,
                   comparisonLabel + " | " +
                       buildRouteChangeNotice(beforeMetrics, afterMetrics,
                                              g_trafficComparison.routeDifference));
    showResult(comparisonLabel + "\n" +
               buildRouteChangeNotice(beforeMetrics, afterMetrics,
                                      g_trafficComparison.routeDifference));
}

void refreshDispatchControlState()
{
    if (!g_graph || g_legacyButtons.size() < 11)
        return;

    const VehicleExecutionState& execution = g_graph->getVehicleExecutionState();
    const DeliveryRouteResult& route = g_graph->getLastDeliveryRoute();
    const BOOL canPlan = execution.active ? FALSE : TRUE;
    const BOOL canAdvance =
        GuiState::canAdvanceFullDelivery(g_lastPlanMode, execution.active, route) ? TRUE : FALSE;
    const BOOL canReset =
        (execution.active || route.reachable || execution.totalOrderCount > 0) ? TRUE : FALSE;

    EnableWindow(g_legacyButtons[LEGACY_BUTTON_FULL_DISTANCE], canPlan);
    EnableWindow(g_legacyButtons[LEGACY_BUTTON_FULL_COST], canPlan);
    EnableWindow(g_legacyButtons[LEGACY_BUTTON_FULL_FASTEST], canPlan);
    EnableWindow(g_legacyButtons[LEGACY_BUTTON_ADVANCE], canAdvance);
    EnableWindow(g_legacyButtons[LEGACY_BUTTON_RESET], canReset);
    if (g_dispatchPlanStatus)
    {
        SetWindowTextA(g_dispatchPlanStatus,
                       execution.active
                           ? "Vehicle active. Reset before planning a new route."
                           : "Select a warehouse and planning strategy.");
    }
}

void refreshDispatchView()
{
    refreshDispatchWarehouseCombo();
    refreshDispatchSchedule();
    refreshDispatchSummary();
    refreshRouteHistoryView();
    refreshDispatchControlState();
}

void showDispatchView(HWND hwnd, UiLayout::DispatchView view)
{
    g_shellState.dispatchView = view;
    refreshDispatchView();
    updateContextPanelVisibility(hwnd);
    applyUiLayout(hwnd);
    refreshShellState(hwnd);
}

std::vector<RoadListItem> g_trafficRows;

void trackTrafficControl(HWND control)
{
    if (control)
        g_trafficControls.push_back(control);
}

bool trafficControlHasFocus()
{
    const HWND focused = GetFocus();
    return std::find(g_trafficControls.begin(), g_trafficControls.end(), focused) !=
           g_trafficControls.end();
}

bool roadIsOnActiveRoute(const Edge* edge)
{
    if (!g_graph || !edge)
        return false;
    const std::vector<int>& path = g_graph->getLastDeliveryRoute().path;
    for (size_t i = 0; i + 1 < path.size(); ++i)
    {
        if (path[i] == edge->from && path[i + 1] == edge->to)
            return true;
    }
    return false;
}

void refreshTrafficDetails()
{
    if (!g_trafficDetails || !g_graph)
        return;

    const Edge* edge =
        g_graph->findEdge(g_shellState.selectedTrafficRoadFrom,
                          g_shellState.selectedTrafficRoadTo);
    if (!edge || edge->trafficStatus != TRAFFIC_CONGESTED)
    {
        g_shellState.selectedTrafficRoadFrom = 0;
        g_shellState.selectedTrafficRoadTo = 0;
        SetWindowTextA(g_trafficDetails, "No congested road selected.");
        return;
    }

    const double delay = std::max(0.0, edge->time - edge->baseTime);
    const double delayPercent =
        edge->baseTime > 0.0 ? delay / edge->baseTime * 100.0 : 0.0;
    std::ostringstream details;
    details << "Road: " << edge->from << " -> " << edge->to << "\r\n";
    details << std::fixed << std::setprecision(2);
    details << "Base time: " << edge->baseTime << "\r\n";
    details << "Current time: " << edge->time << "\r\n";
    details << "Delay: " << delay << " (" << std::setprecision(1) << delayPercent
            << "%)\r\n";
    details << "Distance: " << std::setprecision(2) << edge->distance << "\r\n";
    details << "Cost: " << edge->cost << "\r\n";
    details << "On active route: " << (roadIsOnActiveRoute(edge) ? "Yes" : "No");
    SetWindowTextA(g_trafficDetails, details.str().c_str());
}

void refreshTrafficList()
{
    if (!g_trafficList || !g_graph)
        return;

    const int previousFrom = g_shellState.selectedTrafficRoadFrom;
    const int previousTo = g_shellState.selectedTrafficRoadTo;
    g_trafficRows.clear();
    for (int i = 0; i < g_graph->getNodeCount(); ++i)
    {
        const Node* node = g_graph->getNodeAt(i);
        for (const Edge* edge = node->firstEdge; edge; edge = edge->next)
        {
            if (edge->trafficStatus != TRAFFIC_CONGESTED)
                continue;
            g_trafficRows.push_back(
                {edge->from, edge->to, edge->baseTime, edge->time, edge->distance,
                 edge->cost, true});
        }
    }
    std::sort(g_trafficRows.begin(), g_trafficRows.end(),
              [](const RoadListItem& left, const RoadListItem& right) {
                  if (left.from != right.from)
                      return left.from < right.from;
                  return left.to < right.to;
              });

    SendMessageA(g_trafficList, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(g_trafficList);
    int selectedRow = -1;
    int previousRow = -1;
    for (size_t i = 0; i < g_trafficRows.size(); ++i)
    {
        const RoadListItem& road = g_trafficRows[i];
        const std::string routeText =
            std::to_string(road.from) + " -> " + std::to_string(road.to);
        std::ostringstream timeText;
        timeText << std::fixed << std::setprecision(2) << road.time;
        std::ostringstream delayText;
        delayText << std::fixed << std::setprecision(2)
                  << std::max(0.0, road.time - road.baseTime);

        LVITEMA item = {};
        item.mask = LVIF_TEXT | LVIF_PARAM;
        item.iItem = static_cast<int>(i);
        item.pszText = const_cast<char*>(routeText.c_str());
        item.lParam = static_cast<LPARAM>(i);
        const int row = ListView_InsertItem(g_trafficList, &item);
        ListView_SetItemText(g_trafficList, row, 1,
                             const_cast<char*>(timeText.str().c_str()));
        ListView_SetItemText(g_trafficList, row, 2,
                             const_cast<char*>(delayText.str().c_str()));
        ListView_SetItemText(g_trafficList, row, 3, const_cast<char*>("Congested"));
        if (road.from == previousFrom && road.to == previousTo)
            previousRow = row;
    }

    selectedRow = previousRow;
    if (selectedRow < 0 && previousFrom == 0 && !g_trafficRows.empty())
        selectedRow = 0;
    if (selectedRow >= 0)
    {
        const RoadListItem& selected =
            g_trafficRows[static_cast<size_t>(selectedRow)];
        g_shellState.selectedTrafficRoadFrom = selected.from;
        g_shellState.selectedTrafficRoadTo = selected.to;
        ListView_SetItemState(g_trafficList, selectedRow,
                              LVIS_SELECTED | LVIS_FOCUSED,
                              LVIS_SELECTED | LVIS_FOCUSED);
        ListView_EnsureVisible(g_trafficList, selectedRow, FALSE);
    }
    else
    {
        g_shellState.selectedTrafficRoadFrom = 0;
        g_shellState.selectedTrafficRoadTo = 0;
    }
    SendMessageA(g_trafficList, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(g_trafficList, nullptr, TRUE);
    refreshTrafficDetails();
}

void refreshTrafficSummary()
{
    if (!g_trafficSummary || !g_graph)
        return;

    const VehicleExecutionState& execution = g_graph->getVehicleExecutionState();
    std::ostringstream summary;
    summary << "Scenario: " << (g_demoScenarioActive ? "Traffic demo" : "Normal data")
            << "\r\n";
    summary << "Congested roads: " << g_trafficRows.size() << "\r\n";
    summary << "Automatic update: "
            << (g_demoScenarioActive
                    ? "Paused for demo"
                    : (g_trafficAutoUpdateEnabled ? "On (every 30 seconds)" : "Off"))
            << "\r\n";
    summary << "Vehicle execution: " << (execution.active ? "Active" : "Inactive") << "\r\n";
    summary << "Route mode: " << planModeText(g_lastPlanMode);
    SetWindowTextA(g_trafficSummary, summary.str().c_str());
    if (g_trafficAutoStatus)
    {
        SetWindowTextA(g_trafficAutoStatus,
                       g_trafficAutoUpdateEnabled ? "Auto Update: On" : "Auto Update: Paused");
    }
}

TrafficRouteMetrics calculateDisplayRouteMetrics(const DeliveryRouteResult& route)
{
    TrafficRouteMetrics metrics;
    if (!g_graph || !route.reachable)
        return metrics;

    for (size_t i = 0; i + 1 < route.path.size(); ++i)
    {
        const Edge* edge = g_graph->findEdge(route.path[i], route.path[i + 1]);
        if (!edge)
            continue;
        metrics.distance += edge->distance;
        metrics.cost += edge->cost;
        metrics.time += edge->time;
    }
    return metrics;
}

void refreshTrafficComparison()
{
    if (!g_trafficComparisonOutput)
        return;

    if (!g_trafficComparison.valid && !g_trafficComparison.failed)
    {
        if (g_pendingTrafficImpact.valid)
        {
            std::ostringstream pending;
            pending << "Traffic impact pending\r\n";
            pending << g_pendingTrafficImpact.triggerText << "\r\n";
            pending << "Affected roads: "
                    << g_pendingTrafficImpact.changedActiveRoads << " changed | "
                    << g_pendingTrafficImpact.affectedActiveRoads << " congested\r\n";
            pending << std::fixed << std::setprecision(2);
            pending << "Current route time: "
                    << g_pendingTrafficImpact.beforeMetrics.time << " -> "
                    << g_pendingTrafficImpact.afterTrafficMetrics.time << " min\r\n";
            pending << "Delta: "
                    << g_pendingTrafficImpact.afterTrafficMetrics.time -
                           g_pendingTrafficImpact.beforeMetrics.time
                    << " min\r\n";
            pending << "Route unchanged. Click Replan to generate and compare a new route.";
            SetWindowTextA(g_trafficComparisonOutput, pending.str().c_str());
        }
        else
        {
            SetWindowTextA(g_trafficComparisonOutput, g_trafficComparison.statusText.c_str());
        }
        return;
    }

    std::ostringstream report;
    report << g_trafficComparison.statusText << "\r\n";
    if (!g_trafficComparison.triggerText.empty())
        report << "Trigger: " << g_trafficComparison.triggerText << "\r\n";
    if (!g_trafficComparison.triggerRoads.empty())
    {
        report << "Trigger roads:";
        const size_t shownRoads =
            std::min<size_t>(4, g_trafficComparison.triggerRoads.size());
        for (size_t i = 0; i < shownRoads; ++i)
        {
            report << " " << g_trafficComparison.triggerRoads[i].first << "->"
                   << g_trafficComparison.triggerRoads[i].second;
        }
        if (g_trafficComparison.triggerRoads.size() > shownRoads)
            report << " (+" << g_trafficComparison.triggerRoads.size() - shownRoads << ")";
        report << "\r\n";
    }
    if (g_trafficComparison.triggerNodeId > 0)
        report << "Trigger node: " << g_trafficComparison.triggerNodeId << "\r\n";

    if (!g_trafficComparison.valid)
    {
        report << "Previous route retained. After-route comparison is unavailable.";
        SetWindowTextA(g_trafficComparisonOutput, report.str().c_str());
        return;
    }

    report << std::fixed << std::setprecision(2);
    if (g_trafficComparison.hasWithoutReplanMetrics)
    {
        const double savedMinutes =
            g_trafficComparison.withoutReplanMetrics.time -
            g_trafficComparison.afterMetrics.time;
        const double savedPercent =
            g_trafficComparison.withoutReplanMetrics.time > 1e-9
                ? savedMinutes / g_trafficComparison.withoutReplanMetrics.time * 100.0
                : 0.0;
        report << "REPLAN VALUE: "
               << (savedMinutes >= -0.05 ? "saves " : "adds ") << std::setprecision(1)
               << std::abs(savedMinutes) << " min (" << std::setprecision(0)
               << std::abs(savedPercent) << "%) vs keeping affected route\r\n";
        report << std::setprecision(2);
        report << "Original: distance " << g_trafficComparison.beforeMetrics.distance
               << " | cost " << g_trafficComparison.beforeMetrics.cost << " | time "
               << g_trafficComparison.beforeMetrics.time << " min\r\n";
        report << "If no replan: distance "
               << g_trafficComparison.withoutReplanMetrics.distance << " | cost "
               << g_trafficComparison.withoutReplanMetrics.cost << " | time "
               << g_trafficComparison.withoutReplanMetrics.time << " min\r\n";
        report << "Replanned: distance " << g_trafficComparison.afterMetrics.distance
               << " | cost " << g_trafficComparison.afterMetrics.cost << " | time "
               << g_trafficComparison.afterMetrics.time << " min\r\n";
    }
    else
    {
        report << "Before: distance " << g_trafficComparison.beforeMetrics.distance
               << " | cost " << g_trafficComparison.beforeMetrics.cost << " | time "
               << g_trafficComparison.beforeMetrics.time << " min\r\n";
        report << "After:  distance " << g_trafficComparison.afterMetrics.distance
               << " | cost " << g_trafficComparison.afterMetrics.cost << " | time "
               << g_trafficComparison.afterMetrics.time << " min\r\n";
        report << "Change: distance "
               << g_trafficComparison.afterMetrics.distance -
                      g_trafficComparison.beforeMetrics.distance
               << " | cost "
               << g_trafficComparison.afterMetrics.cost -
                      g_trafficComparison.beforeMetrics.cost
               << " | time "
               << g_trafficComparison.afterMetrics.time -
                      g_trafficComparison.beforeMetrics.time
               << " min\r\n";
    }
    report << "Changed active roads: " << g_trafficComparison.changedActiveRoads
           << " | threshold roads: " << g_trafficComparison.affectedActiveRoads << "\r\n";
    report << "Route diff: " << g_trafficComparison.routeDifference.commonEdges.size()
           << " common | " << g_trafficComparison.routeDifference.removedEdges.size()
           << " removed | " << g_trafficComparison.routeDifference.addedEdges.size()
           << " added\r\n";
    auto appendRoadList = [&](const char* label,
                              const std::vector<std::pair<int, int>>& roads)
    {
        report << label << ":";
        const size_t shown = std::min<size_t>(6, roads.size());
        for (size_t i = 0; i < shown; ++i)
            report << " " << roads[i].first << "->" << roads[i].second;
        if (roads.size() > shown)
            report << " (+" << roads.size() - shown << ")";
        report << "\r\n";
    };
    if (!g_trafficComparison.routeDifference.removedEdges.empty())
        appendRoadList("Removed", g_trafficComparison.routeDifference.removedEdges);
    if (!g_trafficComparison.routeDifference.addedEdges.empty())
        appendRoadList("Added", g_trafficComparison.routeDifference.addedEdges);

    const std::vector<GuiState::RouteDifference::StopOrderChange>& stopChanges =
        g_trafficComparison.routeDifference.stopOrderChanges;
    report << "Stop changes: " << stopChanges.size();
    const size_t shownStops = std::min<size_t>(5, stopChanges.size());
    for (size_t i = 0; i < shownStops; ++i)
    {
        const GuiState::RouteDifference::StopOrderChange& change = stopChanges[i];
        report << "\r\n  Stop " << change.destinationId << ": ";
        if (change.beforePosition == 0)
            report << "new at #" << change.afterPosition;
        else if (change.afterPosition == 0)
            report << "removed (was #" << change.beforePosition << ")";
        else
            report << "#" << change.beforePosition << " -> #" << change.afterPosition;
    }
    if (stopChanges.size() > shownStops)
        report << "\r\n  ... " << stopChanges.size() - shownStops << " more";
    SetWindowTextA(g_trafficComparisonOutput, report.str().c_str());
}

void refreshTrafficView()
{
    refreshTrafficList();
    refreshTrafficSummary();
    refreshTrafficComparison();
}

void restoreSavedGraphContext(HWND hwnd)
{
    if (!g_savedGraph)
        return;

    g_graph = std::move(g_savedGraph);
    g_demoScenarioActive = false;
    g_lastPlanMode = g_savedPlanMode;
    g_lastStartId = g_savedStartId;
    g_lastEndId = g_savedEndId;
    g_lastWarehouseId = g_savedWarehouseId;
    g_lastStrategy = g_savedStrategy;
    g_highlightedRoadFrom = g_savedHighlightedRoadFrom;
    g_highlightedRoadTo = g_savedHighlightedRoadTo;
    g_trafficComparison = g_savedTrafficComparison;
    g_pendingTrafficImpact = g_savedPendingTrafficImpact;
    g_routeViewMode = g_savedRouteViewMode;
    g_trafficAutoUpdateEnabled = g_savedTrafficAutoUpdateEnabled;
    g_routeHistory = g_savedRouteHistory;
    g_nextRouteVersion = g_savedNextRouteVersion;
    g_selectedRouteHistoryIndex =
        g_routeHistory.empty() ? -1 : static_cast<int>(g_routeHistory.size()) - 1;
    applyTrafficTimerState(hwnd);
}

void refreshAllGraphDependentViews(HWND hwnd)
{
    refreshNodeList();
    refreshRoadNodeCombos();
    refreshRoadList();
    refreshRoutingNodeCombos();
    refreshOrderDestinationCombo();
    refreshOrderList();
    refreshDispatchView();
    refreshTrafficView();
    updateContextPanelVisibility(hwnd);
    applyUiLayout(hwnd);
    refreshShellState(hwnd);
    if (g_canvas)
        InvalidateRect(g_canvas, nullptr, TRUE);
}

bool loadTrafficDemoScenario(HWND hwnd, std::string& message)
{
    if (g_demoScenarioActive)
    {
        message = "Traffic demo is already active.";
        return false;
    }

    g_savedGraph = std::move(g_graph);
    g_savedPlanMode = g_lastPlanMode;
    g_savedStartId = g_lastStartId;
    g_savedEndId = g_lastEndId;
    g_savedWarehouseId = g_lastWarehouseId;
    g_savedStrategy = g_lastStrategy;
    g_savedHighlightedRoadFrom = g_highlightedRoadFrom;
    g_savedHighlightedRoadTo = g_highlightedRoadTo;
    g_savedTrafficComparison = g_trafficComparison;
    g_savedPendingTrafficImpact = g_pendingTrafficImpact;
    g_savedRouteViewMode = g_routeViewMode;
    g_savedRouteHistory = g_routeHistory;
    g_savedNextRouteVersion = g_nextRouteVersion;
    g_savedTrafficAutoUpdateEnabled = g_trafficAutoUpdateEnabled;
    g_trafficAutoUpdateEnabled = false;
    applyTrafficTimerState(hwnd);

    g_graph = std::make_unique<Graph>();
    bool loaded = false;
    const std::string loadOutput = captureOutput([&] {
        loaded = g_graph->loadFromFile("data/logistics_traffic_demo.txt");
    });
    if (!loaded)
    {
        restoreSavedGraphContext(hwnd);
        message = "Traffic demo could not be loaded.\n" + loadOutput;
        return false;
    }

    std::string planOutput = captureOutput([&] {
        g_graph->planFullDelivery(1, ROUTE_WEIGHT_TIME);
    });
    if (!GuiState::isCompleteFullDeliveryRoute(g_graph->getLastDeliveryRoute()))
    {
        restoreSavedGraphContext(hwnd);
        message = "Traffic demo planning failed.\n" + planOutput;
        return false;
    }

    const DeliveryRouteResult beforeRoute = g_graph->getLastDeliveryRoute();
    const TrafficRouteMetrics beforeMetrics = calculateDisplayRouteMetrics(beforeRoute);
    resetRouteHistory();
    appendRevisionForRoute("Demo initial plan", beforeRoute, true);
    Edge* jammedEdge = const_cast<Edge*>(g_graph->findEdge(3, 6));
    if (!jammedEdge)
    {
        restoreSavedGraphContext(hwnd);
        message = "Traffic demo could not find the configured congestion road.";
        return false;
    }
    jammedEdge->trafficStatus = TRAFFIC_CONGESTED;
    jammedEdge->time = jammedEdge->baseTime * 2.5;

    g_demoScenarioActive = true;
    g_lastPlanMode = LastPlanMode::FULL;
    g_lastWarehouseId = 1;
    g_lastStrategy = ROUTE_WEIGHT_TIME;
    g_lastStartId = 0;
    g_lastEndId = 0;
    g_highlightedRoadFrom = 3;
    g_highlightedRoadTo = 6;
    g_trafficComparison = TrafficComparisonSnapshot();
    g_pendingTrafficImpact = PendingTrafficImpact();
    g_pendingTrafficImpact.valid = true;
    g_pendingTrafficImpact.routeBefore = beforeRoute;
    g_pendingTrafficImpact.beforeMetrics = beforeMetrics;
    g_pendingTrafficImpact.afterTrafficMetrics = calculateDisplayRouteMetrics(beforeRoute);
    g_pendingTrafficImpact.changedActiveRoads = 1;
    g_pendingTrafficImpact.affectedActiveRoads = 1;
    g_pendingTrafficImpact.changedRoads = {{3, 6}};
    g_pendingTrafficImpact.triggerText = "Deterministic congestion on road 3 -> 6.";
    g_trafficComparison.statusText =
        "Traffic demo is ready. The current route has not been replanned.";
    g_routeViewMode = RouteViewMode::PLAN;
    {
        std::ostringstream notice;
        notice << "Demo route affected | time " << std::fixed << std::setprecision(1)
               << beforeMetrics.time << " -> "
               << g_pendingTrafficImpact.afterTrafficMetrics.time << " min ("
               << formatSignedMinutes(g_pendingTrafficImpact.afterTrafficMetrics.time -
                                      beforeMetrics.time)
               << ") | click Replan";
        setRouteNotice(RouteNoticeKind::INFO, notice.str());
    }
    g_canvasView = CanvasViewState();

    message = "Traffic demo loaded with deterministic congestion on 3 -> 6.\n";
    message += "Current route is unchanged. Select Replan to generate and compare a new route.";
    showResult(message);
    showDispatchPlanResult(planOutput);
    refreshAllGraphDependentViews(hwnd);
    return true;
}

bool restoreNormalGraphAfterDemo(HWND hwnd, std::string& message)
{
    if (!g_demoScenarioActive || !g_savedGraph)
    {
        message = "No traffic demo is active.";
        return false;
    }

    restoreSavedGraphContext(hwnd);
    g_canvasView = CanvasViewState();
    message = "Normal logistics data restored.";
    showResult(message);
    refreshAllGraphDependentViews(hwnd);
    return true;
}

bool isLegacyDiagnosticsControl(HWND control)
{
    return control == g_contextGroupLabel ||
           control == g_legacyButtons[LEGACY_BUTTON_MATRIX] ||
           control == g_legacyButtons[LEGACY_BUTTON_LIST];
}

bool isLegacyRoutingButton(HWND control)
{
    return control == g_legacyButtons[LEGACY_BUTTON_DISTANCE] ||
           control == g_legacyButtons[LEGACY_BUTTON_COST] ||
           control == g_legacyButtons[LEGACY_BUTTON_FASTEST];
}

bool isLegacyRoutingPageControl(HWND control)
{
    return control == g_contextGroupLabel || isLegacyRoutingButton(control);
}

bool isLegacyDispatchPlanButton(HWND control)
{
    return control == g_legacyButtons[LEGACY_BUTTON_FULL_DISTANCE] ||
           control == g_legacyButtons[LEGACY_BUTTON_FULL_COST] ||
           control == g_legacyButtons[LEGACY_BUTTON_FULL_FASTEST];
}

bool isLegacyDispatchExecuteButton(HWND control)
{
    return control == g_legacyButtons[LEGACY_BUTTON_ADVANCE] ||
           control == g_legacyButtons[LEGACY_BUTTON_RESET];
}

bool isLegacyTrafficButton(HWND control)
{
    return control == g_legacyButtons[LEGACY_BUTTON_TRAFFIC];
}

bool isLegacyTrafficPageControl(HWND control)
{
    return isLegacyTrafficButton(control);
}

void updateContextPanelVisibility(HWND hwnd)
{
    (void)hwnd;
    const HWND focusedBeforeUpdate = GetFocus();
    const bool contextPage = g_shellState.inspectorPage == UiLayout::InspectorPage::CONTEXT;
    const bool networkPageContext =
        contextPage && g_shellState.activeModule == UiLayout::Module::NETWORK;
    const bool nodesContext =
        contextPage && g_shellState.activeModule == UiLayout::Module::NETWORK &&
        g_shellState.networkPage == UiLayout::NetworkPage::NODES;
    const bool roadsContext =
        networkPageContext && g_shellState.networkPage == UiLayout::NetworkPage::ROADS;
    const bool diagnosticsContext =
        networkPageContext && g_shellState.networkPage == UiLayout::NetworkPage::DIAGNOSTICS;
    const bool routingContext =
        contextPage && g_shellState.activeModule == UiLayout::Module::ROUTING;
    const bool dispatchContext =
        contextPage && g_shellState.activeModule == UiLayout::Module::DISPATCH;
    const bool dispatchPlanView =
        dispatchContext && g_shellState.dispatchView == UiLayout::DispatchView::PLAN;
    const bool dispatchExecuteView =
        dispatchContext && g_shellState.dispatchView == UiLayout::DispatchView::EXECUTE;
    const bool dispatchHistoryView =
        dispatchContext && g_shellState.dispatchView == UiLayout::DispatchView::HISTORY;
    const bool ordersContext =
        contextPage && g_shellState.activeModule == UiLayout::Module::ORDERS;
    const bool trafficContext =
        contextPage && g_shellState.activeModule == UiLayout::Module::TRAFFIC;

    if (!roadsContext && !diagnosticsContext && !routingContext && !dispatchContext &&
        !ordersContext && !trafficContext && legacyControlHasFocus())
        SetFocus(g_inspectorContextButton);
    if (!nodesContext && nodeControlHasFocus())
        SetFocus(g_inspectorContextButton);
    if (!roadsContext && roadControlHasFocus())
        SetFocus(g_inspectorContextButton);
    if (!routingContext && routingControlHasFocus())
        SetFocus(g_inspectorContextButton);
    if (!ordersContext && orderControlHasFocus())
        SetFocus(g_inspectorContextButton);
    if (!dispatchContext && dispatchControlHasFocus())
        SetFocus(g_inspectorContextButton);
    if (!trafficContext && trafficControlHasFocus())
        SetFocus(g_inspectorContextButton);

    ShowWindow(g_inspectorText,
               contextPage && !networkPageContext && !routingContext && !dispatchContext &&
                       !ordersContext && !trafficContext
                   ? SW_SHOW
                   : SW_HIDE);
    SetWindowTextA(g_contextGroupLabel,
                   diagnosticsContext
                       ? "Network diagnostics"
                       : (routingContext ? "Route nodes" : "Path planning"));
    for (HWND control : g_legacyControls)
    {
        bool visible = false;
        if (diagnosticsContext)
            visible = isLegacyDiagnosticsControl(control);
        else if (routingContext)
            visible = isLegacyRoutingPageControl(control);
        else if (dispatchContext)
            visible = (dispatchPlanView && isLegacyDispatchPlanButton(control)) ||
                      (dispatchExecuteView && isLegacyDispatchExecuteButton(control));
        else if (trafficContext)
            visible = isLegacyTrafficPageControl(control);
        ShowWindow(control, visible ? SW_SHOW : SW_HIDE);
    }

    const bool showNetworkTabs =
        contextPage && g_shellState.activeModule == UiLayout::Module::NETWORK;
    ShowWindow(g_networkNodesTab, showNetworkTabs ? SW_SHOW : SW_HIDE);
    ShowWindow(g_networkRoadsTab, showNetworkTabs ? SW_SHOW : SW_HIDE);
    ShowWindow(g_networkDiagnosticsTab, showNetworkTabs ? SW_SHOW : SW_HIDE);
    ShowWindow(g_diagnosticsOutput, diagnosticsContext ? SW_SHOW : SW_HIDE);
    ShowWindow(g_routingOutput, routingContext ? SW_SHOW : SW_HIDE);
    ShowWindow(g_routingStartLabel, routingContext ? SW_SHOW : SW_HIDE);
    ShowWindow(g_routingEndLabel, routingContext ? SW_SHOW : SW_HIDE);
    ShowWindow(g_routingStartCombo, routingContext ? SW_SHOW : SW_HIDE);
    ShowWindow(g_routingEndCombo, routingContext ? SW_SHOW : SW_HIDE);
    ShowWindow(g_routingSwapButton, routingContext ? SW_SHOW : SW_HIDE);

    const bool orderListView =
        ordersContext && g_shellState.orderView == UiLayout::OrderView::LIST;
    const bool orderAddView =
        ordersContext && g_shellState.orderView == UiLayout::OrderView::ADD_URGENT;
    ShowWindow(g_orderListViewButton, ordersContext ? SW_SHOW : SW_HIDE);
    ShowWindow(g_orderAddViewButton, ordersContext ? SW_SHOW : SW_HIDE);
    ShowWindow(g_orderList, orderListView ? SW_SHOW : SW_HIDE);
    ShowWindow(g_orderDetails, orderListView ? SW_SHOW : SW_HIDE);
    for (HWND label : g_orderFormLabels)
        ShowWindow(label, orderAddView ? SW_SHOW : SW_HIDE);
    ShowWindow(g_orderDestinationCombo, orderAddView ? SW_SHOW : SW_HIDE);
    for (HWND input : g_orderFormInputs)
        ShowWindow(input, orderAddView ? SW_SHOW : SW_HIDE);
    ShowWindow(g_orderStatusLabel, orderAddView ? SW_SHOW : SW_HIDE);
    ShowWindow(g_orderReplanCheck, orderAddView ? SW_SHOW : SW_HIDE);
    ShowWindow(g_orderAddButton, orderAddView ? SW_SHOW : SW_HIDE);
    ShowWindow(g_orderFormMessage, orderAddView ? SW_SHOW : SW_HIDE);
    if (orderAddView)
    {
        const bool vehicleActive = g_graph->getVehicleExecutionState().active;
        const bool canInsert =
            GuiState::canInsertUrgentOrder(g_lastPlanMode,
                                           vehicleActive, g_lastWarehouseId);
        EnableWindow(g_orderReplanCheck, canInsert ? TRUE : FALSE);
        EnableWindow(g_orderAddButton, (canInsert || !vehicleActive) ? TRUE : FALSE);
        SetWindowTextA(
            g_orderStatusLabel,
            canInsert ? "Active full delivery: choose whether to replan or add only."
                      : (vehicleActive ? "Active delivery is not ready for replanning."
                                       : "No active delivery: order will be added as pending."));
    }

    ShowWindow(g_dispatchPlanViewButton, dispatchContext ? SW_SHOW : SW_HIDE);
    ShowWindow(g_dispatchExecuteViewButton, dispatchContext ? SW_SHOW : SW_HIDE);
    ShowWindow(g_dispatchHistoryViewButton, dispatchContext ? SW_SHOW : SW_HIDE);
    ShowWindow(g_dispatchWarehouseLabel, dispatchPlanView ? SW_SHOW : SW_HIDE);
    ShowWindow(g_dispatchWarehouseCombo, dispatchPlanView ? SW_SHOW : SW_HIDE);
    ShowWindow(g_dispatchPlanStatus, dispatchPlanView ? SW_SHOW : SW_HIDE);
    ShowWindow(g_dispatchPlanOutput, dispatchPlanView ? SW_SHOW : SW_HIDE);
    ShowWindow(g_dispatchSummary, dispatchExecuteView ? SW_SHOW : SW_HIDE);
    ShowWindow(g_dispatchSchedule, dispatchExecuteView ? SW_SHOW : SW_HIDE);
    ShowWindow(g_dispatchStopDetails, dispatchExecuteView ? SW_SHOW : SW_HIDE);
    ShowWindow(g_routeHistoryList, dispatchHistoryView ? SW_SHOW : SW_HIDE);
    ShowWindow(g_routeHistoryDetails, dispatchHistoryView ? SW_SHOW : SW_HIDE);
    ShowWindow(g_routeHistoryCompareButton, dispatchHistoryView ? SW_SHOW : SW_HIDE);
    ShowWindow(g_trafficSummary, trafficContext ? SW_SHOW : SW_HIDE);
    ShowWindow(g_trafficList, trafficContext ? SW_SHOW : SW_HIDE);
    ShowWindow(g_trafficDetails, trafficContext ? SW_SHOW : SW_HIDE);
    ShowWindow(g_trafficAutoStatus, trafficContext ? SW_SHOW : SW_HIDE);
    ShowWindow(g_trafficComparisonOutput, trafficContext ? SW_SHOW : SW_HIDE);
    ShowWindow(g_trafficDemoButton, trafficContext ? SW_SHOW : SW_HIDE);
    ShowWindow(g_trafficRestoreButton, trafficContext ? SW_SHOW : SW_HIDE);
    if (trafficContext)
    {
        EnableWindow(g_trafficDemoButton, g_demoScenarioActive ? FALSE : TRUE);
        EnableWindow(g_trafficRestoreButton, g_demoScenarioActive ? TRUE : FALSE);
        EnableWindow(g_trafficAutoStatus, g_demoScenarioActive ? FALSE : TRUE);
    }

    const bool listView = nodesContext && g_shellState.nodeView == UiLayout::NodeView::LIST;
    const bool addView = nodesContext && g_shellState.nodeView == UiLayout::NodeView::ADD;
    ShowWindow(g_nodeListViewButton, nodesContext ? SW_SHOW : SW_HIDE);
    ShowWindow(g_nodeAddViewButton, nodesContext ? SW_SHOW : SW_HIDE);
    ShowWindow(g_nodeList, listView ? SW_SHOW : SW_HIDE);
    ShowWindow(g_nodeDetails, listView ? SW_SHOW : SW_HIDE);
    ShowWindow(g_nodeDeleteButton, listView ? SW_SHOW : SW_HIDE);

    for (HWND label : g_nodeFormLabels)
        ShowWindow(label, addView ? SW_SHOW : SW_HIDE);
    for (HWND input : g_nodeFormInputs)
        ShowWindow(input, addView ? SW_SHOW : SW_HIDE);
    ShowWindow(g_nodeAddButton, addView ? SW_SHOW : SW_HIDE);
    ShowWindow(g_nodeFormMessage, addView ? SW_SHOW : SW_HIDE);

    const bool roadListView =
        roadsContext && g_shellState.roadView == UiLayout::RoadView::LIST;
    const bool roadAddView =
        roadsContext && g_shellState.roadView == UiLayout::RoadView::ADD;
    ShowWindow(g_roadListViewButton, roadsContext ? SW_SHOW : SW_HIDE);
    ShowWindow(g_roadAddViewButton, roadsContext ? SW_SHOW : SW_HIDE);
    ShowWindow(g_roadList, roadListView ? SW_SHOW : SW_HIDE);
    ShowWindow(g_roadDetails, roadListView ? SW_SHOW : SW_HIDE);
    ShowWindow(g_roadDeleteButton, roadListView ? SW_SHOW : SW_HIDE);
    for (HWND label : g_roadFormLabels)
        ShowWindow(label, roadAddView ? SW_SHOW : SW_HIDE);
    ShowWindow(g_roadFromCombo, roadAddView ? SW_SHOW : SW_HIDE);
    ShowWindow(g_roadToCombo, roadAddView ? SW_SHOW : SW_HIDE);
    for (HWND input : g_roadFormInputs)
        ShowWindow(input, roadAddView ? SW_SHOW : SW_HIDE);
    ShowWindow(g_roadAddButton, roadAddView ? SW_SHOW : SW_HIDE);
    ShowWindow(g_roadFormMessage, roadAddView ? SW_SHOW : SW_HIDE);

    if (focusedBeforeUpdate && !IsWindowVisible(focusedBeforeUpdate))
    {
        if (nodesContext)
        {
            if (listView)
                SetFocus(g_nodeList);
            else if (addView)
                SetFocus(g_nodeFormInputs[0]);
            else
                SetFocus(g_inspectorContextButton);
        }
        else if (roadsContext)
        {
            if (roadListView)
                SetFocus(g_roadList);
            else if (roadAddView)
                SetFocus(g_roadFromCombo);
            else
                SetFocus(g_inspectorContextButton);
        }
        else if (diagnosticsContext)
        {
            SetFocus(g_legacyButtons[LEGACY_BUTTON_MATRIX]);
        }
        else if (routingContext)
        {
            SetFocus(g_routingStartCombo);
        }
        else if (dispatchContext)
        {
            if (dispatchPlanView)
                SetFocus(g_dispatchWarehouseCombo);
            else if (dispatchExecuteView)
                SetFocus(g_dispatchSchedule);
            else
                SetFocus(g_inspectorContextButton);
        }
        else if (ordersContext)
        {
            if (orderListView)
                SetFocus(g_orderList);
            else if (orderAddView)
                SetFocus(g_orderFormInputs[0]);
            else
                SetFocus(g_inspectorContextButton);
        }
        else if (trafficContext)
        {
            SetFocus(g_trafficList);
        }
        else
        {
            SetFocus(g_inspectorContextButton);
        }
    }
}

void showNetworkNodeView(HWND hwnd, UiLayout::NodeView view)
{
    g_shellState.nodeView = view;
    updateContextPanelVisibility(hwnd);
    if (view == UiLayout::NodeView::LIST)
        refreshNodeList();
    applyUiLayout(hwnd);
    refreshShellState(hwnd);
}

bool executeAddNodeCommand(HWND hwnd, int id, const std::string& name, NodeType type, double x,
                           double y, std::string& output)
{
    const bool nodeExistedBefore = g_graph->getNodeById(id) != nullptr;
    const bool executionWasActive = g_graph->getVehicleExecutionState().active;
    output = captureOutput([&] { g_graph->addNode(id, name, type, x, y); });
    if (output.empty())
        output = "Node added. (No error was reported.)";

    const bool nodeExistsAfter = g_graph->getNodeById(id) != nullptr;
    const bool added = !nodeExistedBefore && nodeExistsAfter;
    if (added)
    {
        clearGuiPlanContext(output, true, executionWasActive);
        g_shellState.selectedNodeId = id;
        g_shellState.nodeView = UiLayout::NodeView::LIST;
        g_canvasView = CanvasViewState();
    }

    refreshNodeList();
    updateContextPanelVisibility(hwnd);
    refreshShellState(hwnd);
    return added;
}

bool executeDeleteNodeCommand(HWND hwnd, int id, std::string& output)
{
    const bool nodeExistedBefore = g_graph->getNodeById(id) != nullptr;
    const bool executionWasActive = g_graph->getVehicleExecutionState().active;
    output = captureOutput([&] { g_graph->deleteNode(id); });

    const bool nodeExistsAfter = g_graph->getNodeById(id) != nullptr;
    const bool deleted = nodeExistedBefore && !nodeExistsAfter;
    if (deleted)
    {
        clearGuiPlanContext(output, true, executionWasActive);
        if (g_shellState.selectedNodeId == id)
            g_shellState.selectedNodeId = 0;
    }

    refreshNodeList();
    updateContextPanelVisibility(hwnd);
    refreshShellState(hwnd);
    return deleted;
}

void showInspectorPage(HWND hwnd, UiLayout::InspectorPage page)
{
    g_shellState.inspectorPage = page;
    updateContextPanelVisibility(hwnd);
    if (page == UiLayout::InspectorPage::CONTEXT &&
        g_shellState.activeModule == UiLayout::Module::NETWORK)
    {
        refreshNodeList();
    }
    applyUiLayout(hwnd);
    refreshShellState(hwnd);
}

void activateModule(HWND hwnd, UiLayout::Module module)
{
    g_shellState.activeModule = module;
    g_shellState.inspectorPage = UiLayout::InspectorPage::CONTEXT;
    if (module == UiLayout::Module::ROUTING)
    {
        refreshRoutingNodeCombos();
        if (g_graph && g_graph->getVehicleExecutionState().active)
            showRoutingResult("Routing is locked while a full delivery is active. "
                              "Finish or reset the current delivery first.");
    }
    else if (module == UiLayout::Module::ORDERS)
    {
        refreshOrderDestinationCombo();
        refreshOrderList();
    }
    else if (module == UiLayout::Module::DISPATCH)
    {
        refreshDispatchView();
    }
    else if (module == UiLayout::Module::TRAFFIC)
    {
        refreshTrafficView();
    }
    updateContextPanelVisibility(hwnd);
    if (g_shellState.inspectorPage == UiLayout::InspectorPage::CONTEXT &&
        module == UiLayout::Module::NETWORK)
    {
        refreshNodeList();
    }
    applyUiLayout(hwnd);
    refreshShellState(hwnd);
}

bool handleShellCommand(HWND hwnd, int command)
{
    switch (command)
    {
    case ID_NAV_OVERVIEW:
        activateModule(hwnd, UiLayout::Module::OVERVIEW);
        return true;
    case ID_NAV_NETWORK:
        activateModule(hwnd, UiLayout::Module::NETWORK);
        return true;
    case ID_NAV_ROUTING:
        activateModule(hwnd, UiLayout::Module::ROUTING);
        return true;
    case ID_NAV_ORDERS:
        activateModule(hwnd, UiLayout::Module::ORDERS);
        return true;
    case ID_NAV_DISPATCH:
        activateModule(hwnd, UiLayout::Module::DISPATCH);
        return true;
    case ID_NAV_TRAFFIC:
        activateModule(hwnd, UiLayout::Module::TRAFFIC);
        return true;
    case ID_INSPECTOR_CONTEXT:
        showInspectorPage(hwnd, UiLayout::InspectorPage::CONTEXT);
        return true;
    case ID_NETWORK_NODES:
        g_shellState.networkPage = UiLayout::NetworkPage::NODES;
        updateContextPanelVisibility(hwnd);
        applyUiLayout(hwnd);
        refreshShellState(hwnd);
        return true;
    case ID_NETWORK_ROADS:
        g_shellState.networkPage = UiLayout::NetworkPage::ROADS;
        refreshRoadNodeCombos();
        refreshRoadList();
        updateContextPanelVisibility(hwnd);
        applyUiLayout(hwnd);
        refreshShellState(hwnd);
        return true;
    case ID_NETWORK_DIAGNOSTICS:
        g_shellState.networkPage = UiLayout::NetworkPage::DIAGNOSTICS;
        updateContextPanelVisibility(hwnd);
        applyUiLayout(hwnd);
        refreshShellState(hwnd);
        return true;
    case ID_NODE_VIEW_LIST:
        showNetworkNodeView(hwnd, UiLayout::NodeView::LIST);
        return true;
    case ID_NODE_VIEW_ADD:
        showNetworkNodeView(hwnd, UiLayout::NodeView::ADD);
        return true;
    case ID_ROAD_VIEW_LIST:
        showNetworkRoadView(hwnd, UiLayout::RoadView::LIST);
        return true;
    case ID_ROAD_VIEW_ADD:
        showNetworkRoadView(hwnd, UiLayout::RoadView::ADD);
        return true;
    case ID_ROUTING_SWAP:
    {
        const int startId = comboNodeId(g_routingStartCombo);
        const int endId = comboNodeId(g_routingEndCombo);
        if (startId != 0 && endId != 0)
        {
            selectComboNodeId(g_routingStartCombo, endId);
            selectComboNodeId(g_routingEndCombo, startId);
        }
        return true;
    }
    case ID_ORDER_VIEW_LIST:
        showOrderView(hwnd, UiLayout::OrderView::LIST);
        return true;
    case ID_ORDER_VIEW_ADD:
        showOrderView(hwnd, UiLayout::OrderView::ADD_URGENT);
        return true;
    case ID_DISPATCH_VIEW_PLAN:
        showDispatchView(hwnd, UiLayout::DispatchView::PLAN);
        return true;
    case ID_DISPATCH_VIEW_EXECUTE:
        showDispatchView(hwnd, UiLayout::DispatchView::EXECUTE);
        return true;
    case ID_DISPATCH_VIEW_HISTORY:
        showDispatchView(hwnd, UiLayout::DispatchView::HISTORY);
        return true;
    case ID_TRAFFIC_DEMO:
    {
        std::string message;
        const bool result = loadTrafficDemoScenario(hwnd, message);
        if (!result)
        {
            showResult(message);
            refreshAllGraphDependentViews(hwnd);
        }
        return true;
    }
    case ID_TRAFFIC_RESTORE:
    {
        std::string message;
        if (!restoreNormalGraphAfterDemo(hwnd, message))
            showResult(message);
        return true;
    }
    case ID_TRAFFIC_AUTO_TOGGLE:
        if (!g_demoScenarioActive)
        {
            g_trafficAutoUpdateEnabled = !g_trafficAutoUpdateEnabled;
            applyTrafficTimerState(hwnd);
            refreshTrafficView();
            refreshShellState(hwnd);
            showResult(g_trafficAutoUpdateEnabled
                           ? "Automatic traffic updates enabled."
                           : "Automatic traffic updates paused.");
        }
        return true;
    case ID_ROUTE_VIEW_PLAN:
        g_routeViewMode = RouteViewMode::PLAN;
        refreshShellState(hwnd);
        return true;
    case ID_ROUTE_VIEW_BEFORE:
        if (routeComparisonHasBefore())
            g_routeViewMode = RouteViewMode::BEFORE;
        refreshShellState(hwnd);
        return true;
    case ID_ROUTE_VIEW_DIFF:
        if (routeComparisonAvailable())
            g_routeViewMode = RouteViewMode::DIFF;
        refreshShellState(hwnd);
        return true;
    case ID_ROUTE_VIEW_AFTER:
        if (routeComparisonAvailable())
            g_routeViewMode = RouteViewMode::AFTER;
        refreshShellState(hwnd);
        return true;
    case ID_NOTICE_DISMISS:
        clearRouteNotice();
        refreshShellState(hwnd);
        return true;
    case ID_TOGGLE_LOG:
        if (g_shellState.logExpanded && GetFocus() == g_result)
            SetFocus(g_logToggleButton);
        g_shellState.logExpanded = !g_shellState.logExpanded;
        applyUiLayout(hwnd);
        refreshShellState(hwnd);
        return true;
    default:
        return false;
    }
}

void drawOwnerButton(const DRAWITEMSTRUCT& item)
{
    if (item.CtlID >= ID_NAV_OVERVIEW && item.CtlID <= ID_NAV_TRAFFIC)
    {
        const int index = item.CtlID - ID_NAV_OVERVIEW;
        const bool selected = index == static_cast<int>(g_shellState.activeModule);
        HBRUSH background = CreateSolidBrush(selected ? RGB(37, 99, 153) : RGB(15, 39, 66));
        FillRect(item.hDC, &item.rcItem, background);
        DeleteObject(background);

        SetBkMode(item.hDC, TRANSPARENT);
        SetTextColor(item.hDC, RGB(255, 255, 255));
        HFONT font = CreateFontA(-16, 0, 0, 0, selected ? FW_SEMIBOLD : FW_NORMAL, FALSE, FALSE,
                                 FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                                 CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, "Segoe UI");
        HGDIOBJ oldFont = SelectObject(item.hDC, font);
        char text[128] = {};
        GetWindowTextA(item.hwndItem, text, static_cast<int>(sizeof(text)));
        RECT textRect = item.rcItem;
        textRect.left += 16;
        DrawTextA(item.hDC, text, -1, &textRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        SelectObject(item.hDC, oldFont);
        DeleteObject(font);
        return;
    }

    if (item.CtlID == ID_INSPECTOR_CONTEXT)
    {
        HBRUSH background = CreateSolidBrush(RGB(15, 109, 189));
        FillRect(item.hDC, &item.rcItem, background);
        DeleteObject(background);

        char text[64] = {};
        GetWindowTextA(item.hwndItem, text, static_cast<int>(sizeof(text)));
        SetBkMode(item.hDC, TRANSPARENT);
        SetTextColor(item.hDC, RGB(255, 255, 255));
        RECT textRect = item.rcItem;
        DrawTextA(item.hDC, text, -1, &textRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        return;
    }

    const bool networkTab =
        item.CtlID >= ID_NETWORK_NODES && item.CtlID <= ID_NETWORK_DIAGNOSTICS;
    const bool nodeViewTab = item.CtlID == ID_NODE_VIEW_LIST || item.CtlID == ID_NODE_VIEW_ADD;
    const bool roadViewTab = item.CtlID == ID_ROAD_VIEW_LIST || item.CtlID == ID_ROAD_VIEW_ADD;
    const bool orderViewTab =
        item.CtlID == ID_ORDER_VIEW_LIST || item.CtlID == ID_ORDER_VIEW_ADD;
    const bool dispatchViewTab =
        item.CtlID == ID_DISPATCH_VIEW_PLAN || item.CtlID == ID_DISPATCH_VIEW_EXECUTE ||
        item.CtlID == ID_DISPATCH_VIEW_HISTORY;
    const bool routeViewTab =
        item.CtlID >= ID_ROUTE_VIEW_PLAN && item.CtlID <= ID_ROUTE_VIEW_AFTER;
    if (networkTab || nodeViewTab || roadViewTab || orderViewTab || dispatchViewTab ||
        routeViewTab)
    {
        bool selected = false;
        if (item.CtlID == ID_NETWORK_NODES)
            selected = g_shellState.networkPage == UiLayout::NetworkPage::NODES;
        else if (item.CtlID == ID_NETWORK_ROADS)
            selected = g_shellState.networkPage == UiLayout::NetworkPage::ROADS;
        else if (item.CtlID == ID_NETWORK_DIAGNOSTICS)
            selected = g_shellState.networkPage == UiLayout::NetworkPage::DIAGNOSTICS;
        else if (item.CtlID == ID_NODE_VIEW_LIST)
            selected = g_shellState.nodeView == UiLayout::NodeView::LIST;
        else if (item.CtlID == ID_NODE_VIEW_ADD)
            selected = g_shellState.nodeView == UiLayout::NodeView::ADD;
        else if (item.CtlID == ID_ROAD_VIEW_LIST)
            selected = g_shellState.roadView == UiLayout::RoadView::LIST;
        else if (item.CtlID == ID_ROAD_VIEW_ADD)
            selected = g_shellState.roadView == UiLayout::RoadView::ADD;
        else if (item.CtlID == ID_ORDER_VIEW_LIST)
            selected = g_shellState.orderView == UiLayout::OrderView::LIST;
        else if (item.CtlID == ID_ORDER_VIEW_ADD)
            selected = g_shellState.orderView == UiLayout::OrderView::ADD_URGENT;
        else if (item.CtlID == ID_DISPATCH_VIEW_PLAN)
            selected = g_shellState.dispatchView == UiLayout::DispatchView::PLAN;
        else if (item.CtlID == ID_DISPATCH_VIEW_EXECUTE)
            selected = g_shellState.dispatchView == UiLayout::DispatchView::EXECUTE;
        else if (item.CtlID == ID_DISPATCH_VIEW_HISTORY)
            selected = g_shellState.dispatchView == UiLayout::DispatchView::HISTORY;
        else if (item.CtlID == ID_ROUTE_VIEW_PLAN)
            selected = g_routeViewMode == RouteViewMode::PLAN;
        else if (item.CtlID == ID_ROUTE_VIEW_BEFORE)
            selected = g_routeViewMode == RouteViewMode::BEFORE;
        else if (item.CtlID == ID_ROUTE_VIEW_DIFF)
            selected = g_routeViewMode == RouteViewMode::DIFF;
        else if (item.CtlID == ID_ROUTE_VIEW_AFTER)
            selected = g_routeViewMode == RouteViewMode::AFTER;

        const bool disabled = (item.itemState & ODS_DISABLED) != 0;
        HBRUSH background =
            CreateSolidBrush(selected ? RGB(15, 109, 189)
                                      : (disabled ? RGB(242, 244, 247) : RGB(232, 238, 245)));
        FillRect(item.hDC, &item.rcItem, background);
        DeleteObject(background);

        char text[64] = {};
        GetWindowTextA(item.hwndItem, text, static_cast<int>(sizeof(text)));
        SetBkMode(item.hDC, TRANSPARENT);
        SetTextColor(item.hDC, selected ? RGB(255, 255, 255)
                                       : (disabled ? RGB(155, 164, 174) : RGB(38, 50, 63)));
        RECT textRect = item.rcItem;
        DrawTextA(item.hDC, text, -1, &textRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
}

void paintShell(HWND hwnd, HDC target)
{
    RECT client = {};
    GetClientRect(hwnd, &client);
    const UiLayout::LayoutRects layout =
        UiLayout::calculateLayout(client.right, client.bottom, g_shellState.logExpanded);

    auto fill = [&](const UiLayout::Rect& rect, COLORREF color) {
        RECT area = {rect.x, rect.y, rect.x + rect.width, rect.y + rect.height};
        HBRUSH brush = CreateSolidBrush(color);
        FillRect(target, &area, brush);
        DeleteObject(brush);
    };

    fill({0, 0, client.right, client.bottom}, RGB(244, 247, 250));
    fill(layout.topBar, RGB(15, 39, 66));
    fill(layout.navigation, RGB(15, 39, 66));
    fill(layout.canvasToolbar, RGB(255, 255, 255));
    fill(layout.inspector, RGB(255, 255, 255));
    fill(layout.logHeader, RGB(255, 255, 255));
    fill(layout.statusBar, RGB(232, 238, 245));

    SetBkMode(target, TRANSPARENT);
    SetTextColor(target, RGB(255, 255, 255));
    HFONT titleFont =
        CreateFontA(-22, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                    OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                    DEFAULT_PITCH, "Segoe UI");
    HFONT smallFont =
        CreateFontA(-15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                    OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                    DEFAULT_PITCH, "Segoe UI");
    HGDIOBJ oldFont = SelectObject(target, titleFont);
    TextOutA(target, 16, 13, "E-Commerce Logistics Control", -1);

    SelectObject(target, smallFont);
    std::ostringstream topStatus;
    topStatus << "Plan: " << planModeText(g_lastPlanMode) << "   |   Vehicle: "
              << (g_graph && g_graph->getVehicleExecutionState().active ? "Running" : "Idle");
    if (g_demoScenarioActive)
        topStatus << "   |   Demo Scenario";
    const std::string topStatusText = topStatus.str();
    RECT topText = {layout.topBar.width - 380, 16, layout.topBar.width - 18, 38};
    DrawTextA(target, topStatusText.c_str(), -1, &topText,
              DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

    if (g_routeNotice.visible)
    {
        RECT noticeRect = {360, 10, layout.topBar.width - 470, 42};
        if (noticeRect.right - noticeRect.left > 160)
        {
            COLORREF noticeColor = RGB(71, 85, 105);
            if (g_routeNotice.kind == RouteNoticeKind::SUCCESS)
                noticeColor = RGB(15, 109, 189);
            else if (g_routeNotice.kind == RouteNoticeKind::WARNING)
                noticeColor = RGB(180, 83, 9);
            else if (g_routeNotice.kind == RouteNoticeKind::INFO)
                noticeColor = RGB(30, 64, 105);

            HBRUSH noticeBrush = CreateSolidBrush(noticeColor);
            HGDIOBJ previousBrush = SelectObject(target, noticeBrush);
            HGDIOBJ previousPen = SelectObject(target, GetStockObject(NULL_PEN));
            RoundRect(target, noticeRect.left, noticeRect.top, noticeRect.right,
                      noticeRect.bottom, 12, 12);
            SelectObject(target, previousPen);
            SelectObject(target, previousBrush);
            DeleteObject(noticeBrush);

            RECT noticeTextRect = noticeRect;
            noticeTextRect.left += 12;
            noticeTextRect.right -= 10;
            SetBkMode(target, TRANSPARENT);
            SetTextColor(target, RGB(255, 255, 255));
            DrawTextA(target, g_routeNotice.text.c_str(), -1, &noticeTextRect,
                      DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        }
    }

    std::ostringstream statusText;
    statusText << "Nodes " << (g_graph ? g_graph->getNodeCount() : 0) << "   |   Roads "
               << countGraphRoads() << "   |   Orders "
               << (g_graph ? g_graph->getOrderCount() : 0) << "   |   Congested "
               << countCongestedRoads() << "   |   Log "
               << (g_shellState.logExpanded ? "Open" : "Closed");
    SetTextColor(target, RGB(45, 58, 72));
    RECT statusRect = {16, layout.statusBar.y + 3, layout.statusBar.width - 16,
                       layout.statusBar.y + layout.statusBar.height - 3};
    DrawTextA(target, statusText.str().c_str(), -1, &statusRect,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    SelectObject(target, oldFont);
    DeleteObject(titleFont);
    DeleteObject(smallFont);
}

struct GraphViewport
{
    double minX;
    double maxX;
    double minY;
    double maxY;
    double scale;
    int offsetX;
    int offsetY;

    POINT map(double x, double y) const
    {
        return {offsetX + static_cast<int>(std::lround((x - minX) * scale)),
                offsetY + static_cast<int>(std::lround((maxY - y) * scale))};
    }
};

GraphViewport makeViewport(HWND hwnd)
{
    RECT client = {};
    GetClientRect(hwnd, &client);

    GraphViewport view = {0, 1, 0, 1, 1, 40, 142};
    if (!g_graph || g_graph->getNodeCount() == 0)
        return view;

    const Node* first = g_graph->getNodeAt(0);
    view.minX = view.maxX = first->x;
    view.minY = view.maxY = first->y;

    for (int i = 1; i < g_graph->getNodeCount(); ++i)
    {
        const Node* node = g_graph->getNodeAt(i);
        view.minX = std::min(view.minX, node->x);
        view.maxX = std::max(view.maxX, node->x);
        view.minY = std::min(view.minY, node->y);
        view.maxY = std::max(view.maxY, node->y);
    }

    constexpr double leftPadding = 28.0;
    constexpr double rightPadding = 28.0;
    constexpr double topPadding = 142.0;
    constexpr double bottomPadding = 46.0;
    const double usableWidth =
        std::max(1.0, static_cast<double>(client.right) - leftPadding - rightPadding);
    const double usableHeight =
        std::max(1.0, static_cast<double>(client.bottom) - topPadding - bottomPadding);
    const double rangeX = std::max(1.0, view.maxX - view.minX);
    const double rangeY = std::max(1.0, view.maxY - view.minY);
    const double baseScale = std::min(usableWidth / rangeX, usableHeight / rangeY);

    view.scale = baseScale * std::clamp(g_canvasView.zoom, 0.55, 4.0);
    view.offsetX = static_cast<int>(std::lround(
        leftPadding + (usableWidth - rangeX * view.scale) / 2.0 + g_canvasView.panX));
    view.offsetY = static_cast<int>(std::lround(
        topPadding + (usableHeight - rangeY * view.scale) / 2.0 + g_canvasView.panY));
    return view;
}

void zoomCanvasAt(HWND hwnd, POINT cursor, double factor)
{
    if (!g_graph || g_graph->getNodeCount() == 0)
        return;

    const GraphViewport before = makeViewport(hwnd);
    if (before.scale <= 0.0)
        return;

    const double worldX = before.minX + (cursor.x - before.offsetX) / before.scale;
    const double worldY = before.maxY - (cursor.y - before.offsetY) / before.scale;
    const double nextZoom = std::clamp(g_canvasView.zoom * factor, 0.55, 4.0);
    if (std::abs(nextZoom - g_canvasView.zoom) < 1e-9)
        return;

    g_canvasView.zoom = nextZoom;
    const GraphViewport after = makeViewport(hwnd);
    const POINT mapped = after.map(worldX, worldY);
    g_canvasView.panX += cursor.x - mapped.x;
    g_canvasView.panY += cursor.y - mapped.y;
    InvalidateRect(hwnd, nullptr, FALSE);
}

void zoomCanvas(HWND hwnd, double factor)
{
    RECT client = {};
    GetClientRect(hwnd, &client);
    zoomCanvasAt(hwnd, {client.right / 2, client.bottom / 2}, factor);
}

void resetCanvasView(HWND hwnd)
{
    g_canvasView.zoom = 1.0;
    g_canvasView.panX = 0.0;
    g_canvasView.panY = 0.0;
    InvalidateRect(hwnd, nullptr, FALSE);
}

void drawArrow(HDC dc, POINT from, POINT to, COLORREF color, int width, POINT laneOffset = {0, 0},
               bool dashed = false)
{
    from.x += laneOffset.x;
    from.y += laneOffset.y;
    to.x += laneOffset.x;
    to.y += laneOffset.y;

    const double dx = static_cast<double>(to.x - from.x);
    const double dy = static_cast<double>(to.y - from.y);
    const double length = std::sqrt(dx * dx + dy * dy);
    if (length < 1.0)
        return;

    const double ux = dx / length;
    const double uy = dy / length;
    const double px = -uy;
    const double py = ux;
    const int nodeRadius = 14;

    POINT lineStart = {from.x + static_cast<int>(ux * nodeRadius),
                       from.y + static_cast<int>(uy * nodeRadius)};
    POINT lineEnd = {to.x - static_cast<int>(ux * nodeRadius),
                     to.y - static_cast<int>(uy * nodeRadius)};

    HPEN pen = CreatePen(PS_SOLID, width, color);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    if (dashed)
    {
        const double lineLength = std::max(0.0, length - 2.0 * nodeRadius);
        const double dashLength = std::max(9.0, width * 3.0);
        const double gapLength = std::max(6.0, width * 2.0);
        for (double distance = 0.0; distance < lineLength; distance += dashLength + gapLength)
        {
            const double dashEnd = std::min(distance + dashLength, lineLength);
            const POINT dashStart = {
                lineStart.x + static_cast<int>(std::lround(ux * distance)),
                lineStart.y + static_cast<int>(std::lround(uy * distance))};
            const POINT dashFinish = {
                lineStart.x + static_cast<int>(std::lround(ux * dashEnd)),
                lineStart.y + static_cast<int>(std::lround(uy * dashEnd))};
            MoveToEx(dc, dashStart.x, dashStart.y, nullptr);
            LineTo(dc, dashFinish.x, dashFinish.y);
        }
    }
    else
    {
        MoveToEx(dc, lineStart.x, lineStart.y, nullptr);
        LineTo(dc, lineEnd.x, lineEnd.y);
    }
    SelectObject(dc, oldPen);
    DeleteObject(pen);

    POINT arrow[3];
    arrow[0] = lineEnd;
    arrow[1] = {lineEnd.x - static_cast<int>(ux * 10 + px * 5),
                lineEnd.y - static_cast<int>(uy * 10 + py * 5)};
    arrow[2] = {lineEnd.x - static_cast<int>(ux * 10 - px * 5),
                lineEnd.y - static_cast<int>(uy * 10 - py * 5)};

    HBRUSH brush = CreateSolidBrush(color);
    HGDIOBJ oldBrush = SelectObject(dc, brush);
    Polygon(dc, arrow, 3);
    SelectObject(dc, oldBrush);
    DeleteObject(brush);
}

void drawRoadLine(HDC dc, POINT from, POINT to, COLORREF color, int width)
{
    HPEN pen = CreatePen(PS_SOLID, width, color);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    MoveToEx(dc, from.x, from.y, nullptr);
    LineTo(dc, to.x, to.y);
    SelectObject(dc, oldPen);
    DeleteObject(pen);
}

void drawCongestionMarks(HDC dc, POINT from, POINT to)
{
    const double dx = static_cast<double>(to.x - from.x);
    const double dy = static_cast<double>(to.y - from.y);
    const double length = std::sqrt(dx * dx + dy * dy);
    if (length < 42.0)
        return;

    const double ux = dx / length;
    const double uy = dy / length;
    const double nx = -uy;
    const double ny = ux;
    constexpr double nodeClearance = 20.0;
    constexpr double markSpacing = 18.0;
    constexpr double halfMark = 4.0;

    HPEN markPen = CreatePen(PS_SOLID, 2, RGB(145, 60, 8));
    HGDIOBJ oldPen = SelectObject(dc, markPen);
    for (double distance = nodeClearance; distance < length - nodeClearance;
         distance += markSpacing)
    {
        const POINT center = {
            from.x + static_cast<int>(std::lround(ux * distance)),
            from.y + static_cast<int>(std::lround(uy * distance))};
        const POINT markStart = {
            center.x - static_cast<int>(std::lround(nx * halfMark + ux * 2.0)),
            center.y - static_cast<int>(std::lround(ny * halfMark + uy * 2.0))};
        const POINT markEnd = {
            center.x + static_cast<int>(std::lround(nx * halfMark + ux * 2.0)),
            center.y + static_cast<int>(std::lround(ny * halfMark + uy * 2.0))};
        MoveToEx(dc, markStart.x, markStart.y, nullptr);
        LineTo(dc, markEnd.x, markEnd.y);
    }
    SelectObject(dc, oldPen);
    DeleteObject(markPen);
}

void drawVisitBadge(HDC dc, POINT center, int visitIndex,
                    COLORREF accent = RGB(15, 109, 189))
{
    constexpr int radius = 11;
    const int badgeX = center.x;
    const int badgeY = center.y;

    HBRUSH brush = CreateSolidBrush(RGB(249, 252, 255));
    HPEN pen = CreatePen(PS_SOLID, 2, accent);
    HGDIOBJ oldBrush = SelectObject(dc, brush);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    Ellipse(dc, badgeX - radius, badgeY - radius, badgeX + radius, badgeY + radius);
    SelectObject(dc, oldPen);
    SelectObject(dc, oldBrush);
    DeleteObject(pen);
    DeleteObject(brush);

    const std::string text = std::to_string(visitIndex);
    RECT label = {badgeX - radius, badgeY - radius, badgeX + radius, badgeY + radius};
    SetTextColor(dc, accent);
    DrawTextA(dc, text.c_str(), -1, &label, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}
void drawNodeIcon(HDC dc, POINT center, NodeType type, int nodeId = 0)
{
    COLORREF fillColor = RGB(45, 155, 100);
    if (type == WAREHOUSE)
        fillColor = RGB(34, 85, 150);
    else if (type == TRANSFER_STATION)
        fillColor = RGB(92, 107, 124);

    HBRUSH shadow = CreateSolidBrush(RGB(214, 221, 228));
    HGDIOBJ oldBrush = SelectObject(dc, shadow);
    HGDIOBJ oldPen = SelectObject(dc, GetStockObject(NULL_PEN));
    Ellipse(dc, center.x - 14, center.y - 12, center.x + 18, center.y + 20);
    SelectObject(dc, oldBrush);
    SelectObject(dc, oldPen);
    DeleteObject(shadow);

    HBRUSH brush = CreateSolidBrush(fillColor);
    HPEN border = CreatePen(PS_SOLID, 2, RGB(255, 255, 255));
    oldBrush = SelectObject(dc, brush);
    oldPen = SelectObject(dc, border);
    Ellipse(dc, center.x - 15, center.y - 15, center.x + 15, center.y + 15);
    SelectObject(dc, oldPen);
    SelectObject(dc, oldBrush);
    DeleteObject(border);
    DeleteObject(brush);

    HBRUSH glyphBrush = CreateSolidBrush(RGB(255, 255, 255));
    HPEN glyphPen = CreatePen(PS_SOLID, 1, RGB(255, 255, 255));
    oldBrush = SelectObject(dc, glyphBrush);
    oldPen = SelectObject(dc, glyphPen);

    if (type == WAREHOUSE)
    {
        POINT roof[] = {{center.x - 11, center.y - 2}, {center.x, center.y - 12},
                        {center.x + 11, center.y - 2}};
        Polygon(dc, roof, 3);
        Rectangle(dc, center.x - 9, center.y - 2, center.x + 9, center.y + 11);
        HBRUSH doorBrush = CreateSolidBrush(fillColor);
        HGDIOBJ lastBrush = SelectObject(dc, doorBrush);
        Rectangle(dc, center.x - 2, center.y + 4, center.x + 3, center.y + 11);
        SelectObject(dc, lastBrush);
        DeleteObject(doorBrush);
    }
    else if (type == DELIVERY_POINT)
    {
        POINT roof[] = {{center.x - 11, center.y - 1}, {center.x, center.y - 12},
                        {center.x + 11, center.y - 1}};
        Polygon(dc, roof, 3);
        Rectangle(dc, center.x - 8, center.y - 1, center.x + 8, center.y + 10);
        HBRUSH doorBrush = CreateSolidBrush(fillColor);
        HGDIOBJ lastBrush = SelectObject(dc, doorBrush);
        Rectangle(dc, center.x - 2, center.y + 3, center.x + 3, center.y + 10);
        SelectObject(dc, lastBrush);
        DeleteObject(doorBrush);
    }
    else
    {
        MoveToEx(dc, center.x - 9, center.y - 4, nullptr);
        LineTo(dc, center.x + 7, center.y - 4);
        POINT arrowA[] = {{center.x + 8, center.y - 4}, {center.x + 3, center.y - 8},
                          {center.x + 3, center.y}};
        Polygon(dc, arrowA, 3);
        MoveToEx(dc, center.x + 9, center.y + 5, nullptr);
        LineTo(dc, center.x - 7, center.y + 5);
        POINT arrowB[] = {{center.x - 8, center.y + 5}, {center.x - 3, center.y + 1},
                          {center.x - 3, center.y + 9}};
        Polygon(dc, arrowB, 3);
    }

    SelectObject(dc, oldPen);
    SelectObject(dc, oldBrush);
    DeleteObject(glyphPen);
    DeleteObject(glyphBrush);

    if (nodeId > 0)
    {
        const std::string id = std::to_string(nodeId);
        SIZE textSize = {};
        GetTextExtentPoint32A(dc, id.c_str(), static_cast<int>(id.size()), &textSize);
        const int width = std::max(24, static_cast<int>(textSize.cx) + 12);
        RECT label = {center.x - width / 2, center.y + 16, center.x + width / 2,
                      center.y + 31};
        HBRUSH labelBrush = CreateSolidBrush(RGB(255, 255, 255));
        HBRUSH labelBorder = CreateSolidBrush(RGB(210, 217, 225));
        FillRect(dc, &label, labelBrush);
        FrameRect(dc, &label, labelBorder);
        DeleteObject(labelBrush);
        DeleteObject(labelBorder);
        SetTextColor(dc, RGB(38, 48, 60));
        DrawTextA(dc, id.c_str(), -1, &label, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
}

void drawVehicleMarker(HDC dc, POINT nodeCenter)
{
    const POINT marker = {nodeCenter.x + 27, nodeCenter.y - 25};

    HBRUSH shadow = CreateSolidBrush(RGB(205, 212, 220));
    HGDIOBJ oldBrush = SelectObject(dc, shadow);
    HGDIOBJ oldPen = SelectObject(dc, GetStockObject(NULL_PEN));
    Ellipse(dc, marker.x - 20, marker.y + 5, marker.x + 20, marker.y + 13);
    SelectObject(dc, oldPen);
    SelectObject(dc, oldBrush);
    DeleteObject(shadow);

    HBRUSH bodyBrush = CreateSolidBrush(RGB(245, 166, 35));
    HPEN outline = CreatePen(PS_SOLID, 2, RGB(255, 255, 255));
    oldBrush = SelectObject(dc, bodyBrush);
    oldPen = SelectObject(dc, outline);
    RoundRect(dc, marker.x - 19, marker.y - 7, marker.x + 19, marker.y + 8, 10, 10);
    SelectObject(dc, oldPen);
    SelectObject(dc, oldBrush);
    DeleteObject(outline);
    DeleteObject(bodyBrush);

    HBRUSH cabinBrush = CreateSolidBrush(RGB(224, 239, 250));
    HPEN cabinPen = CreatePen(PS_SOLID, 1, RGB(62, 92, 120));
    oldBrush = SelectObject(dc, cabinBrush);
    oldPen = SelectObject(dc, cabinPen);
    RoundRect(dc, marker.x - 10, marker.y - 14, marker.x + 10, marker.y - 1, 7, 7);
    MoveToEx(dc, marker.x, marker.y - 13, nullptr);
    LineTo(dc, marker.x, marker.y - 2);
    SelectObject(dc, oldPen);
    SelectObject(dc, oldBrush);
    DeleteObject(cabinPen);
    DeleteObject(cabinBrush);

    HBRUSH wheelBrush = CreateSolidBrush(RGB(48, 55, 63));
    oldBrush = SelectObject(dc, wheelBrush);
    oldPen = SelectObject(dc, GetStockObject(NULL_PEN));
    Ellipse(dc, marker.x - 13, marker.y + 3, marker.x - 3, marker.y + 13);
    Ellipse(dc, marker.x + 4, marker.y + 3, marker.x + 14, marker.y + 13);
    SelectObject(dc, oldPen);
    SelectObject(dc, oldBrush);
    DeleteObject(wheelBrush);

    HBRUSH lightBrush = CreateSolidBrush(RGB(255, 241, 181));
    oldBrush = SelectObject(dc, lightBrush);
    oldPen = SelectObject(dc, GetStockObject(NULL_PEN));
    Rectangle(dc, marker.x + 14, marker.y - 1, marker.x + 18, marker.y + 3);
    SelectObject(dc, oldPen);
    SelectObject(dc, oldBrush);
    DeleteObject(lightBrush);
}

void drawEdgeWeightLabel(HDC dc, POINT center, const std::string& text, COLORREF color)
{
    SIZE textSize = {};
    GetTextExtentPoint32A(dc, text.c_str(), static_cast<int>(text.size()), &textSize);

    RECT label = {center.x - textSize.cx / 2 - 5, center.y - textSize.cy / 2 - 3,
                   center.x + textSize.cx / 2 + 5, center.y + textSize.cy / 2 + 3};

    HBRUSH background = CreateSolidBrush(RGB(255, 255, 255));
    HBRUSH border = CreateSolidBrush(RGB(215, 220, 226));
    FillRect(dc, &label, background);
    FrameRect(dc, &label, border);
    DeleteObject(background);
    DeleteObject(border);

    SetTextColor(dc, color);
    DrawTextA(dc, text.c_str(), -1, &label, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

void drawNetwork(HWND hwnd, HDC target)
{
    RECT client = {};
    GetClientRect(hwnd, &client);
    const int width = std::max(1L, client.right - client.left);
    const int height = std::max(1L, client.bottom - client.top);

    HDC buffer = CreateCompatibleDC(target);
    HBITMAP bitmap = CreateCompatibleBitmap(target, width, height);
    HGDIOBJ oldBitmap = SelectObject(buffer, bitmap);

    HBRUSH canvasBackground = CreateSolidBrush(RGB(248, 250, 252));
    FillRect(buffer, &client, canvasBackground);
    DeleteObject(canvasBackground);

    RECT headerBand = {0, 0, width, 138};
    HBRUSH headerBrush = CreateSolidBrush(RGB(241, 245, 249));
    FillRect(buffer, &headerBand, headerBrush);
    DeleteObject(headerBrush);
    RECT headerRule = {0, 137, width, 138};
    HBRUSH ruleBrush = CreateSolidBrush(RGB(213, 221, 229));
    FillRect(buffer, &headerRule, ruleBrush);
    DeleteObject(ruleBrush);
    SetBkMode(buffer, TRANSPARENT);

    HFONT font = CreateFontA(-15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                             OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                             DEFAULT_PITCH, "Segoe UI");
    HFONT titleFont = CreateFontA(-26, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                  OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                  DEFAULT_PITCH, "Segoe UI");
    HGDIOBJ oldFont = SelectObject(buffer, font);

    SetTextColor(buffer, RGB(35, 45, 55));
    SelectObject(buffer, titleFont);
    TextOutA(buffer, 24, 16, "Logistics Network", 17);
    SelectObject(buffer, font);

    if (!g_graph || g_graph->getNodeCount() == 0)
    {
        TextOutA(buffer, 20, 50, "No graph data.", 14);
    }
    else
    {
        const GraphViewport view = makeViewport(hwnd);
        const DeliveryRouteResult& route = g_graph->getLastDeliveryRoute();
        const bool comparisonAvailable = routeComparisonAvailable();
        const bool comparisonMode =
            (comparisonAvailable && g_routeViewMode != RouteViewMode::PLAN) ||
            (g_trafficComparison.failed &&
             g_routeViewMode == RouteViewMode::BEFORE && routeComparisonHasBefore());
        constexpr COLORREF PLANNED_ROUTE_COLOR = RGB(15, 109, 189);
        constexpr COLORREF TRAVELED_ROUTE_COLOR = RGB(22, 128, 88);
        constexpr COLORREF COMMON_ROUTE_COLOR = RGB(100, 116, 139);
        constexpr COLORREF REMOVED_ROUTE_COLOR = RGB(194, 65, 12);

        std::map<std::pair<int, int>, bool> baseRoads;
        for (int i = 0; i < g_graph->getNodeCount(); ++i)
        {
            const Node* from = g_graph->getNodeAt(i);
            for (const Edge* edge = from->firstEdge; edge; edge = edge->next)
            {
                if (!g_graph->getNodeById(edge->to))
                    continue;

                const std::pair<int, int> key = {std::min(from->id, edge->to),
                                                 std::max(from->id, edge->to)};
                const bool congested = edge->trafficStatus == TRAFFIC_CONGESTED;
                const auto inserted = baseRoads.emplace(key, congested);
                if (!inserted.second)
                    inserted.first->second = inserted.first->second || congested;
            }
        }

        for (const auto& road : baseRoads)
        {
            const Node* from = g_graph->getNodeById(road.first.first);
            const Node* to = g_graph->getNodeById(road.first.second);
            if (!from || !to)
                continue;

            const POINT fromPoint = view.map(from->x, from->y);
            const POINT toPoint = view.map(to->x, to->y);
            if (road.second)
            {
                drawRoadLine(buffer, fromPoint, toPoint, RGB(255, 255, 255), 6);
                drawRoadLine(buffer, fromPoint, toPoint, RGB(230, 148, 76), 3);
                drawCongestionMarks(buffer, fromPoint, toPoint);
            }
            else
            {
                drawRoadLine(buffer, fromPoint, toPoint, RGB(170, 181, 194), 1);
            }
        }

        if (isRoadHighlighted(g_highlightedRoadFrom, g_highlightedRoadTo))
        {
            const Node* from = g_graph->getNodeById(g_highlightedRoadFrom);
            const Node* to = g_graph->getNodeById(g_highlightedRoadTo);
            if (from && to)
            {
                const POINT fromPoint = view.map(from->x, from->y);
                const POINT toPoint = view.map(to->x, to->y);
                drawRoadLine(buffer, fromPoint, toPoint, RGB(255, 255, 255), 8);
                drawRoadLine(buffer, fromPoint, toPoint, RGB(0, 122, 168), 4);
            }
        }

        const bool hasDepotReturn = !route.visitOrder.empty() && route.returnStartIndex >= 0 &&
                                    route.returnStartIndex < static_cast<int>(route.path.size());
        const size_t outboundEnd =
            hasDepotReturn ? static_cast<size_t>(route.returnStartIndex) : route.path.size();
        const VehicleExecutionState& vehicleState = g_graph->getVehicleExecutionState();
        const bool useExecutedRoute =
            g_lastPlanMode != LastPlanMode::DIRECT && !vehicleState.traveledPath.empty();

        auto drawPathPass = [&](const std::vector<int>& path, size_t beginEdge, size_t endEdge,
                                COLORREF color, int width, bool dashed)
        {
            std::map<std::pair<int, int>, int> pathEdgeUsage;
            for (size_t i = 0; i + 1 < path.size(); ++i)
            {
                const int first = std::min(path[i], path[i + 1]);
                const int second = std::max(path[i], path[i + 1]);
                pathEdgeUsage[{first, second}]++;
            }

            for (size_t i = beginEdge; i < endEdge && i + 1 < path.size(); ++i)
            {
                const Node* from = g_graph->getNodeById(path[i]);
                const Node* to = g_graph->getNodeById(path[i + 1]);
                if (!from || !to)
                    continue;

                const int first = std::min(from->id, to->id);
                const int second = std::max(from->id, to->id);
                const std::pair<int, int> key = {first, second};
                const int totalUses = pathEdgeUsage[key];

                int occurrence = 0;
                for (size_t prior = 0; prior < i; ++prior)
                {
                    const std::pair<int, int> priorKey = {
                        std::min(path[prior], path[prior + 1]),
                        std::max(path[prior], path[prior + 1])};
                    if (priorKey == key)
                        ++occurrence;
                }

                const int laneOffset = occurrence * 6 - (totalUses - 1) * 3;

                const Node* laneFrom = g_graph->getNodeById(first);
                const Node* laneTo = g_graph->getNodeById(second);
                if (!laneFrom || !laneTo)
                    continue;

                const POINT laneFromPoint = view.map(laneFrom->x, laneFrom->y);
                const POINT laneToPoint = view.map(laneTo->x, laneTo->y);
                const double laneDx = static_cast<double>(laneToPoint.x - laneFromPoint.x);
                const double laneDy = static_cast<double>(laneToPoint.y - laneFromPoint.y);
                const double laneLength = std::sqrt(laneDx * laneDx + laneDy * laneDy);
                if (laneLength < 1.0)
                    continue;

                POINT offset = {
                    static_cast<int>(std::lround(-laneDy / laneLength * laneOffset)),
                    static_cast<int>(std::lround(laneDx / laneLength * laneOffset))};

                drawArrow(buffer, view.map(from->x, from->y), view.map(to->x, to->y), color,
                          width, offset, dashed);
            }
        };

        auto drawSegmentPass = [&](const std::vector<std::pair<int, int>>& segments,
                                   COLORREF color, int width, bool dashed, int laneBias)
        {
            std::map<std::pair<int, int>, int> usage;
            for (const auto& segment : segments)
            {
                const int first = std::min(segment.first, segment.second);
                const int second = std::max(segment.first, segment.second);
                ++usage[{first, second}];
            }

            std::map<std::pair<int, int>, int> seen;
            for (const auto& segment : segments)
            {
                const Node* from = g_graph->getNodeById(segment.first);
                const Node* to = g_graph->getNodeById(segment.second);
                if (!from || !to)
                    continue;

                const int first = std::min(from->id, to->id);
                const int second = std::max(from->id, to->id);
                const std::pair<int, int> key = {first, second};
                const int totalUses = usage[key];
                const int occurrence = seen[key]++;
                const int laneOffset = laneBias + occurrence * 6 - (totalUses - 1) * 3;

                const Node* laneFrom = g_graph->getNodeById(first);
                const Node* laneTo = g_graph->getNodeById(second);
                if (!laneFrom || !laneTo)
                    continue;

                const POINT laneFromPoint = view.map(laneFrom->x, laneFrom->y);
                const POINT laneToPoint = view.map(laneTo->x, laneTo->y);
                const double laneDx = static_cast<double>(laneToPoint.x - laneFromPoint.x);
                const double laneDy = static_cast<double>(laneToPoint.y - laneFromPoint.y);
                const double laneLength = std::sqrt(laneDx * laneDx + laneDy * laneDy);
                if (laneLength < 1.0)
                    continue;

                POINT offset = {
                    static_cast<int>(std::lround(-laneDy / laneLength * laneOffset)),
                    static_cast<int>(std::lround(laneDx / laneLength * laneOffset))};

                drawArrow(buffer, view.map(from->x, from->y), view.map(to->x, to->y), color,
                          width, offset, dashed);
            }
        };

        if (comparisonMode)
        {
            if (g_routeViewMode == RouteViewMode::BEFORE)
            {
                const std::vector<int>& beforePath = g_trafficComparison.beforeRoute.path;
                drawPathPass(beforePath, 0, beforePath.size(), RGB(255, 255, 255), 8, false);
                drawPathPass(beforePath, 0, beforePath.size(), REMOVED_ROUTE_COLOR, 3, false);
            }
            else if (g_routeViewMode == RouteViewMode::AFTER)
            {
                const std::vector<int>& afterPath = g_trafficComparison.afterRoute.path;
                drawPathPass(afterPath, 0, afterPath.size(), RGB(255, 255, 255), 8, false);
                drawPathPass(afterPath, 0, afterPath.size(), PLANNED_ROUTE_COLOR, 4, false);
            }
            else
            {
                const GuiState::RouteDifference& difference =
                    g_trafficComparison.routeDifference;
                drawSegmentPass(difference.commonEdges, RGB(255, 255, 255), 7, false, 0);
                drawSegmentPass(difference.commonEdges, COMMON_ROUTE_COLOR, 3, false, 0);
                drawSegmentPass(difference.removedEdges, RGB(255, 255, 255), 7, false, -8);
                drawSegmentPass(difference.removedEdges, REMOVED_ROUTE_COLOR, 4, true, -8);
                drawSegmentPass(difference.addedEdges, RGB(255, 255, 255), 8, false, 8);
                drawSegmentPass(difference.addedEdges, PLANNED_ROUTE_COLOR, 4, false, 8);
            }
        }
        else if (route.reachable && useExecutedRoute)
        {
            size_t plannedBegin = 0;
            if (!route.path.empty() && vehicleState.active)
            {
                const int lastIndex = static_cast<int>(route.path.size()) - 1;
                plannedBegin = static_cast<size_t>(
                    std::clamp(vehicleState.currentPathIndex, 0, lastIndex));
            }

            if (vehicleState.active && plannedBegin < outboundEnd)
            {
                drawPathPass(route.path, plannedBegin, outboundEnd, RGB(255, 255, 255), 8,
                             false);
                drawPathPass(route.path, plannedBegin, outboundEnd, PLANNED_ROUTE_COLOR, 4,
                             false);
            }

            const size_t returnBegin = std::max(plannedBegin, outboundEnd);
            if (vehicleState.active && hasDepotReturn && returnBegin < route.path.size())
            {
                drawPathPass(route.path, returnBegin, route.path.size(), RGB(255, 255, 255), 6,
                             false);
                drawPathPass(route.path, returnBegin, route.path.size(), PLANNED_ROUTE_COLOR, 3,
                             true);
            }

            if (vehicleState.traveledPath.size() > 1)
            {
                drawPathPass(vehicleState.traveledPath, 0, vehicleState.traveledPath.size(),
                             RGB(255, 255, 255), 8, false);
                drawPathPass(vehicleState.traveledPath, 0, vehicleState.traveledPath.size(),
                             TRAVELED_ROUTE_COLOR, 3, false);
            }
        }
        else if (route.reachable)
        {
            drawPathPass(route.path, 0, outboundEnd, RGB(255, 255, 255), 8, false);
            drawPathPass(route.path, 0, outboundEnd, PLANNED_ROUTE_COLOR, 4, false);

            if (hasDepotReturn)
            {
                drawPathPass(route.path, outboundEnd, route.path.size(), RGB(255, 255, 255), 6,
                             false);
                drawPathPass(route.path, outboundEnd, route.path.size(), PLANNED_ROUTE_COLOR, 3,
                             true);
            }
        }

        for (int i = 0; i < g_graph->getNodeCount(); ++i)
        {
            const Node* node = g_graph->getNodeAt(i);
            drawNodeIcon(buffer, view.map(node->x, node->y), node->type, node->id);
        }

        if (g_shellState.selectedNodeId > 0)
        {
            const Node* selectedNode = g_graph->getNodeById(g_shellState.selectedNodeId);
            if (selectedNode)
            {
                const POINT center = view.map(selectedNode->x, selectedNode->y);
                HPEN selectionPen = CreatePen(PS_SOLID, 3, RGB(245, 158, 11));
                HGDIOBJ previousPen = SelectObject(buffer, selectionPen);
                HGDIOBJ previousBrush = SelectObject(buffer, GetStockObject(NULL_BRUSH));
                Ellipse(buffer, center.x - 22, center.y - 22, center.x + 22, center.y + 22);
                SelectObject(buffer, previousBrush);
                SelectObject(buffer, previousPen);
                DeleteObject(selectionPen);
            }
        }

        if (vehicleState.active)
        {
            const Node* vehicleNode = g_graph->getNodeById(vehicleState.currentNodeId);
            if (vehicleNode)
                drawVehicleMarker(buffer, view.map(vehicleNode->x, vehicleNode->y));
        }

        const bool showRouteWeights =
            !comparisonMode && (route.visitOrder.empty() || g_canvasView.zoom >= 1.3);
        if (showRouteWeights)
        {
        std::set<std::pair<int, int>> labeledRouteEdges;
        for (size_t i = 0; i + 1 < outboundEnd; ++i)
        {
            const Node* from = g_graph->getNodeById(route.path[i]);
            const Node* to = g_graph->getNodeById(route.path[i + 1]);
            if (!from || !to || !labeledRouteEdges.insert({from->id, to->id}).second)
                continue;

            const Edge* edge = g_graph->findEdge(from->id, to->id);
            if (!edge)
                continue;

            const POINT fromPoint = view.map(from->x, from->y);
            const POINT toPoint = view.map(to->x, to->y);
            const double dx = static_cast<double>(toPoint.x - fromPoint.x);
            const double dy = static_cast<double>(toPoint.y - fromPoint.y);
            const double length = std::sqrt(dx * dx + dy * dy);
            if (length < 1.0)
                continue;

            POINT center = {
                static_cast<int>(std::lround(fromPoint.x + dx * 0.55 - dy / length * 11.0)),
                static_cast<int>(std::lround(fromPoint.y + dy * 0.55 + dx / length * 11.0))};

            std::ostringstream weightText;
            weightText << routeMetricShortName(route.weightType) << " ";
            if (route.weightType == ROUTE_WEIGHT_DISTANCE)
                weightText << edge->distance;
            else if (route.weightType == ROUTE_WEIGHT_COST)
                weightText << edge->cost;
            else
                weightText << edge->time;
            if (edge->trafficStatus == TRAFFIC_CONGESTED)
                weightText << " +T";

            drawEdgeWeightLabel(buffer, center, weightText.str(),
                                edge->trafficStatus == TRAFFIC_CONGESTED
                                    ? RGB(174, 82, 16)
                                    : RGB(95, 38, 44));
        }

        }

        const DeliveryRouteResult& badgeRoute =
            comparisonMode && g_routeViewMode == RouteViewMode::BEFORE
                ? g_trafficComparison.beforeRoute
                : (comparisonMode ? g_trafficComparison.afterRoute : route);
        const COLORREF badgeAccent =
            comparisonMode && g_routeViewMode == RouteViewMode::BEFORE
                ? COMMON_ROUTE_COLOR
                : PLANNED_ROUTE_COLOR;
        std::set<int> changedStopDestinations;
        if (comparisonMode)
        {
            for (const GuiState::RouteDifference::StopOrderChange& change :
                 g_trafficComparison.routeDifference.stopOrderChanges)
            {
                changedStopDestinations.insert(change.destinationId);
            }
        }
        std::vector<size_t> servicePathIndices(badgeRoute.visitOrder.size(),
                                               badgeRoute.path.size());
        size_t searchStart = 0;

        for (size_t i = 0; i < badgeRoute.visitOrder.size(); ++i)
        {
            for (size_t pathIndex = searchStart + 1; pathIndex < badgeRoute.path.size();
                 ++pathIndex)
            {
                if (badgeRoute.path[pathIndex] == badgeRoute.visitOrder[i])
                {
                    servicePathIndices[i] = pathIndex;
                    searchStart = pathIndex;
                    break;
                }
            }
        }

        for (size_t i = 0; i < servicePathIndices.size(); ++i)
        {
            const size_t pathIndex = servicePathIndices[i];
            if (pathIndex == 0 || pathIndex >= badgeRoute.path.size())
                continue;

            const Node* from = g_graph->getNodeById(badgeRoute.path[pathIndex - 1]);
            const Node* to = g_graph->getNodeById(badgeRoute.path[pathIndex]);
            if (!from || !to)
                continue;

            const POINT fromPoint = view.map(from->x, from->y);
            const POINT toPoint = view.map(to->x, to->y);
            const double dx = static_cast<double>(toPoint.x - fromPoint.x);
            const double dy = static_cast<double>(toPoint.y - fromPoint.y);
            const double length = std::sqrt(dx * dx + dy * dy);
            if (length < 1.0)
                continue;

            POINT badgeCenter = {
                static_cast<int>(std::lround(fromPoint.x + dx * 0.62 - dy / length * 11.0)),
                static_cast<int>(std::lround(fromPoint.y + dy * 0.62 + dx / length * 11.0))};
            const bool stopChanged =
                changedStopDestinations.find(badgeRoute.visitOrder[i]) !=
                changedStopDestinations.end();
            drawVisitBadge(buffer, badgeCenter, static_cast<int>(i) + 1,
                           stopChanged ? REMOVED_ROUTE_COLOR : badgeAccent);
        }

        double outboundWeight = 0.0;
        double returnWeight = 0.0;
        if (route.reachable)
        {
            for (size_t i = 0; i + 1 < route.path.size(); ++i)
            {
                const Edge* edge = g_graph->findEdge(route.path[i], route.path[i + 1]);
                if (!edge)
                    continue;

                double weight = edge->distance;
                if (route.weightType == ROUTE_WEIGHT_COST)
                    weight = edge->cost;
                else if (route.weightType == ROUTE_WEIGHT_TIME)
                    weight = edge->time;
                if (hasDepotReturn && i >= outboundEnd)
                    returnWeight += weight;
                else
                    outboundWeight += weight;
            }
        }

        std::ostringstream summary;
        if (comparisonMode)
        {
            const GuiState::RouteDifference& difference =
                g_trafficComparison.routeDifference;
            if (g_trafficComparison.failed)
            {
                summary << "Replan failed | previous route retained | "
                        << g_trafficComparison.triggerText;
            }
            else
            {
                const char* modeLabel =
                    g_routeViewMode == RouteViewMode::BEFORE
                        ? "Before replan"
                        : (g_routeViewMode == RouteViewMode::AFTER ? "After replan"
                                                                   : "Route difference");
                summary << modeLabel << " | common " << difference.commonEdges.size()
                        << " | removed " << difference.removedEdges.size() << " | added "
                        << difference.addedEdges.size() << " | stops changed "
                        << difference.stopOrderChanges.size() << " | time " << std::fixed
                        << std::setprecision(1) << g_trafficComparison.beforeMetrics.time
                        << " -> " << g_trafficComparison.afterMetrics.time << " min";
            }
        }
        else if (route.reachable)
        {
            if (route.visitOrder.empty())
            {
                summary << "Selected direct route | " << routeMetricName(route.weightType)
                        << " " << std::fixed << std::setprecision(1) << route.totalWeight
                        << routeMetricUnit(route.weightType) << " | travel "
                        << std::setprecision(2) << route.totalTravelTime << " h";
            }
            else
            {
                summary << "Route: " << route.visitOrder.size() << " stops | outbound "
                        << routeMetricShortName(route.weightType) << " " << std::fixed
                        << std::setprecision(1) << outboundWeight
                        << routeMetricUnit(route.weightType);
                if (hasDepotReturn)
                {
                    summary << " | return " << routeMetricShortName(route.weightType) << " "
                            << std::setprecision(1) << returnWeight
                            << routeMetricUnit(route.weightType);
                }
                summary << " | finish " << formatClockTime(route.completionTime)
                        << " | late " << route.lateOrderCount;
            }
        }
        else
        {
            summary << "No selected delivery route.";
        }
        summary << " | view " << std::fixed << std::setprecision(1) << g_canvasView.zoom
                << "x";
        SetTextColor(buffer, RGB(42, 56, 72));
        const std::string summaryText = summary.str();
        TextOutA(buffer, 24, 62, summaryText.c_str(), static_cast<int>(summaryText.size()));

        const VehicleExecutionState& vehicleStatus = g_graph->getVehicleExecutionState();
        const bool showVehicleStatus =
            vehicleStatus.active ||
            (vehicleStatus.totalOrderCount > 0 &&
             vehicleStatus.deliveredOrderCount == vehicleStatus.totalOrderCount);

        if (showVehicleStatus)
        {
            std::ostringstream vehicleText;
            vehicleText << std::fixed << std::setprecision(2);

            if (vehicleStatus.active)
            {
                vehicleText << "Vehicle | Node " << vehicleStatus.currentNodeId << " | Time "
                            << formatClockTime(vehicleStatus.currentTime) << " | Load "
                            << vehicleStatus.currentLoad << "/" << g_graph->getVehicleCapacity()
                            << " | Delivered " << vehicleStatus.deliveredOrderCount << "/"
                            << vehicleStatus.totalOrderCount;

                if (vehicleStatus.nextVisitIndex >= 0 &&
                    vehicleStatus.nextVisitIndex <
                        static_cast<int>(route.visitOrder.size()))
                {
                    vehicleText << " | Next "
                                << route.visitOrder[static_cast<size_t>(
                                       vehicleStatus.nextVisitIndex)];
                }
            }
            else
            {
                vehicleText << "Vehicle | Returned to warehouse " << vehicleStatus.warehouseId
                            << " | Time " << formatClockTime(vehicleStatus.currentTime)
                            << " | Delivered " << vehicleStatus.deliveredOrderCount << "/"
                            << vehicleStatus.totalOrderCount;
            }

            HBRUSH vehicleDot = CreateSolidBrush(RGB(245, 166, 35));
            HGDIOBJ previousBrush = SelectObject(buffer, vehicleDot);
            HGDIOBJ previousPen = SelectObject(buffer, GetStockObject(NULL_PEN));
            Ellipse(buffer, 24, 82, 34, 92);
            SelectObject(buffer, previousPen);
            SelectObject(buffer, previousBrush);
            DeleteObject(vehicleDot);

            SetTextColor(buffer, RGB(96, 61, 8));
            const std::string vehicleStatusText = vehicleText.str();
            TextOutA(buffer, 40, 79, vehicleStatusText.c_str(),
                     static_cast<int>(vehicleStatusText.size()));
        }

        enum class LegendKind
        {
            NODE,
            SOLID_LINE,
            DASHED_LINE,
            JAM
        };
        struct LegendEntry
        {
            LegendKind kind;
            const char* label;
            COLORREF color;
            NodeType nodeType;
        };

        std::vector<LegendEntry> legendEntries = {
            {LegendKind::NODE, "Warehouse", RGB(34, 85, 150), WAREHOUSE},
            {LegendKind::NODE, "Delivery", RGB(45, 155, 100), DELIVERY_POINT},
            {LegendKind::NODE, "Transfer", RGB(108, 119, 132), TRANSFER_STATION}};

        if (comparisonMode)
        {
            if (g_routeViewMode == RouteViewMode::BEFORE)
            {
                legendEntries.push_back({LegendKind::SOLID_LINE, "Before",
                                         REMOVED_ROUTE_COLOR, DELIVERY_POINT});
            }
            else if (g_routeViewMode == RouteViewMode::AFTER)
            {
                legendEntries.push_back({LegendKind::SOLID_LINE, "After",
                                         PLANNED_ROUTE_COLOR, DELIVERY_POINT});
            }
            else
            {
                legendEntries.push_back({LegendKind::SOLID_LINE, "Common",
                                         COMMON_ROUTE_COLOR, DELIVERY_POINT});
                legendEntries.push_back({LegendKind::DASHED_LINE, "Removed",
                                         REMOVED_ROUTE_COLOR, DELIVERY_POINT});
                legendEntries.push_back({LegendKind::SOLID_LINE, "Added",
                                         PLANNED_ROUTE_COLOR, DELIVERY_POINT});
            }
        }
        else
        {
            legendEntries.push_back(
                {LegendKind::SOLID_LINE, "Planned", PLANNED_ROUTE_COLOR, DELIVERY_POINT});
            if (hasDepotReturn)
            {
                legendEntries.push_back(
                    {LegendKind::DASHED_LINE, "Return", PLANNED_ROUTE_COLOR, DELIVERY_POINT});
            }
            if (useExecutedRoute && vehicleState.traveledPath.size() > 1)
            {
                legendEntries.push_back({LegendKind::SOLID_LINE, "Traveled",
                                         TRAVELED_ROUTE_COLOR, DELIVERY_POINT});
            }
        }
        if (countCongestedRoads() > 0)
            legendEntries.push_back(
                {LegendKind::JAM, "Jam", RGB(230, 148, 76), DELIVERY_POINT});

        int legendX = 24;
        for (const LegendEntry& entry : legendEntries)
        {
            if (entry.kind == LegendKind::NODE)
            {
                drawNodeIcon(buffer, {legendX + 9, 120}, entry.nodeType);
            }
            else if (entry.kind == LegendKind::DASHED_LINE)
            {
                HPEN returnPen = CreatePen(PS_SOLID, 3, entry.color);
                HGDIOBJ previousPen = SelectObject(buffer, returnPen);
                for (int dash = 0; dash < 3; ++dash)
                {
                    const int dashX = legendX + dash * 9;
                    MoveToEx(buffer, dashX, 120, nullptr);
                    LineTo(buffer, dashX + 6, 120);
                }
                SelectObject(buffer, previousPen);
                DeleteObject(returnPen);
            }
            else if (entry.kind == LegendKind::JAM)
            {
                HBRUSH brush = CreateSolidBrush(entry.color);
                RECT swatch = {legendX, 114, legendX + 13, 127};
                FillRect(buffer, &swatch, brush);
                DeleteObject(brush);
                HPEN markPen = CreatePen(PS_SOLID, 1, RGB(145, 60, 8));
                HGDIOBJ previousPen = SelectObject(buffer, markPen);
                MoveToEx(buffer, legendX + 2, 126, nullptr);
                LineTo(buffer, legendX + 9, 115);
                MoveToEx(buffer, legendX + 7, 126, nullptr);
                LineTo(buffer, legendX + 13, 116);
                SelectObject(buffer, previousPen);
                DeleteObject(markPen);
            }
            else
            {
                HPEN linePen = CreatePen(PS_SOLID, 3, entry.color);
                HGDIOBJ previousPen = SelectObject(buffer, linePen);
                MoveToEx(buffer, legendX, 120, nullptr);
                LineTo(buffer, legendX + 14, 120);
                SelectObject(buffer, previousPen);
                DeleteObject(linePen);
            }

            SetTextColor(buffer, RGB(70, 78, 88));
            const int labelWidth = static_cast<int>(strlen(entry.label));
            TextOutA(buffer, legendX + 30, 111, entry.label, labelWidth);

            SIZE textSize = {};
            GetTextExtentPoint32A(buffer, entry.label, labelWidth, &textSize);
            legendX += std::max(56, static_cast<int>(textSize.cx) + 34);
        }

        drawVisitBadge(buffer, {legendX + 10, 120}, 1, badgeAccent);
        SetTextColor(buffer, RGB(70, 78, 88));
        TextOutA(buffer, legendX + 30, 111, "Stop order", 10);
        legendX += 112;
        if (comparisonMode && !g_trafficComparison.routeDifference.stopOrderChanges.empty() &&
            legendX + 128 < width)
        {
            drawVisitBadge(buffer, {legendX + 10, 120}, 2, REMOVED_ROUTE_COLOR);
            TextOutA(buffer, legendX + 30, 111, "Changed stop", 12);
        }
    }

    SelectObject(buffer, oldFont);
    DeleteObject(titleFont);
    DeleteObject(font);
    BitBlt(target, 0, 0, width, height, buffer, 0, 0, SRCCOPY);
    SelectObject(buffer, oldBitmap);
    DeleteObject(bitmap);
    DeleteDC(buffer);
}

LRESULT CALLBACK GraphCanvasProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_PAINT:
    {
        PAINTSTRUCT paint = {};
        HDC dc = BeginPaint(hwnd, &paint);
        drawNetwork(hwnd, dc);
        EndPaint(hwnd, &paint);
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_MOUSEWHEEL:
    {
        POINT cursor = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
        ScreenToClient(hwnd, &cursor);
        const int delta = GET_WHEEL_DELTA_WPARAM(wParam);
        zoomCanvasAt(hwnd, cursor, delta > 0 ? 1.15 : 1.0 / 1.15);
        return 0;
    }
    case WM_LBUTTONDOWN:
        SetFocus(hwnd);
        SetCapture(hwnd);
        g_canvasView.dragging = true;
        g_canvasView.lastMouse = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
        return 0;
    case WM_MOUSEMOVE:
        if (g_canvasView.dragging)
        {
            const POINT current = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
            g_canvasView.panX += current.x - g_canvasView.lastMouse.x;
            g_canvasView.panY += current.y - g_canvasView.lastMouse.y;
            g_canvasView.lastMouse = current;
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    case WM_LBUTTONUP:
        if (g_canvasView.dragging)
        {
            g_canvasView.dragging = false;
            ReleaseCapture();
        }
        return 0;
    case WM_CAPTURECHANGED:
        g_canvasView.dragging = false;
        return 0;
    case WM_SETCURSOR:
        if (LOWORD(lParam) == HTCLIENT)
        {
            SetCursor(LoadCursor(nullptr, g_canvasView.dragging ? IDC_SIZEALL : IDC_HAND));
            return TRUE;
        }
        break;
    default:
        return DefWindowProcA(hwnd, message, wParam, lParam);
    }

    return DefWindowProcA(hwnd, message, wParam, lParam);
}

void handleCommand(HWND hwnd, int command)
{
    if (!g_graph)
        return;

    g_highlightedRoadFrom = 0;
    g_highlightedRoadTo = 0;

    try
    {
        std::string output;
        int a = 0, b = 0;
        double c = 0, d = 0, e = 0;

        switch (command)
        {
        case ID_NODE_ADD:
        {
            int nodeId = 0;
            double x = 0.0;
            double y = 0.0;
            const int typeSelection =
                static_cast<int>(SendMessageA(g_nodeTypeCombo, CB_GETCURSEL, 0, 0));
            if (!parseIntControl(g_nodeFormInputs[0], nodeId) ||
                getText(g_nodeFormInputs[1]).empty() || typeSelection < 0 ||
                !parseDoubleControl(g_nodeFormInputs[3], x) ||
                !parseDoubleControl(g_nodeFormInputs[4], y))
            {
                SetWindowTextA(g_nodeFormMessage,
                               "Enter a valid node ID, name, type, X and Y.");
                break;
            }

            NodeType type = DELIVERY_POINT;
            if (typeSelection == 0)
                type = WAREHOUSE;
            else if (typeSelection == 2)
                type = TRANSFER_STATION;

            const bool added = executeAddNodeCommand(
                hwnd, nodeId, getText(g_nodeFormInputs[1]), type, x, y, output);
            SetWindowTextA(g_nodeFormMessage,
                           added ? "Node added successfully." : "Add failed. See log for details.");
            showResult(output);
            break;
        }

        case ID_NODE_DELETE:
            if (g_shellState.selectedNodeId == 0)
            {
                showResult("Select a node before deleting.");
                break;
            }
            executeDeleteNodeCommand(hwnd, g_shellState.selectedNodeId, output);
            showResult(output);
            break;

        case ID_ROAD_ADD:
        {
            const int from = comboNodeId(g_roadFromCombo);
            const int to = comboNodeId(g_roadToCombo);
            if (from <= 0 || to <= 0 || from == to ||
                !parseDoubleControl(g_roadFormInputs[0], c) ||
                !parseDoubleControl(g_roadFormInputs[1], d) ||
                !parseDoubleControl(g_roadFormInputs[2], e) || c < 0 || d < 0 || e < 0)
            {
                SetWindowTextA(g_roadFormMessage,
                               "Select different From/To nodes and enter non-negative weights.");
                break;
            }

            const bool added =
                executeAddRoadCommand(hwnd, from, to, c, d, e, output);
            SetWindowTextA(g_roadFormMessage,
                           added ? "Road added successfully." : "Add failed. See log for details.");
            showResult(output);
            break;
        }

        case ID_ROAD_DELETE:
            if (g_shellState.selectedRoadFrom == 0 || g_shellState.selectedRoadTo == 0)
            {
                showResult("Select a road before deleting.");
                break;
            }
            executeDeleteRoadCommand(hwnd, g_shellState.selectedRoadFrom,
                                     g_shellState.selectedRoadTo, output);
            showResult(output);
            break;

        case ID_SHORTEST:
        case ID_LOWEST_COST:
        case ID_FASTEST:
            a = comboNodeId(g_routingStartCombo);
            b = comboNodeId(g_routingEndCombo);
            if (a <= 0 || b <= 0 || a == b)
            {
                const std::string message =
                    "Select different start and end nodes before running a routing query.";
                showRoutingResult(message);
                showResult(message);
                break;
            }
            if (!GuiState::canRunPointToPointQuery(
                    g_graph->getVehicleExecutionState().active))
            {
                const std::string message =
                    "Point-to-point queries are unavailable while a full delivery is "
                    "being executed. Finish or reset the current delivery first.";
                showRoutingResult(message);
                showResult(message);
                break;
            }
            g_trafficComparison = TrafficComparisonSnapshot();
            g_pendingTrafficImpact = PendingTrafficImpact();
            g_routeViewMode = RouteViewMode::PLAN;
            clearRouteNotice();
            resetRouteHistory();
            output = captureOutput([&] { g_graph->dijkstra(a, b, strategyForCommand(command)); });
            g_lastStartId = a;
            g_lastEndId = b;
            g_lastStrategy = strategyForCommand(command);
            g_lastPlanMode = g_graph->getLastDeliveryRoute().reachable
                                 ? LastPlanMode::DIRECT
                                 : LastPlanMode::NONE;
            if (g_lastPlanMode == LastPlanMode::DIRECT)
                appendRevisionForRoute("Direct query", g_graph->getLastDeliveryRoute(), true);
            showRoutingResult(output);
            showResult(output);
            break;

        case ID_FULL_DISTANCE:
        case ID_FULL_COST:
        case ID_FULL_FASTEST:
            g_trafficComparison = TrafficComparisonSnapshot();
            g_pendingTrafficImpact = PendingTrafficImpact();
            g_routeViewMode = RouteViewMode::PLAN;
            clearRouteNotice();
            resetRouteHistory();
            a = comboNodeId(g_dispatchWarehouseCombo);
            if (a <= 0)
            {
                const std::string message = "Select a warehouse before planning delivery.";
                showDispatchPlanResult(message);
                showResult(message);
                break;
            }
            output = captureOutput([&] {
                g_graph->planFullDelivery(a, strategyForCommand(command));
            });
            g_lastWarehouseId = a;
            g_lastStrategy = strategyForCommand(command);
            g_lastPlanMode =
                GuiState::isCompleteFullDeliveryRoute(g_graph->getLastDeliveryRoute())
                    ? LastPlanMode::FULL
                    : LastPlanMode::NONE;
            if (g_lastPlanMode == LastPlanMode::FULL)
                appendRevisionForRoute("Initial plan", g_graph->getLastDeliveryRoute(), true);
            showDispatchPlanResult(output);
            g_shellState.selectedDispatchStopIndex = 0;
            if (g_lastPlanMode == LastPlanMode::FULL)
                g_shellState.dispatchView = UiLayout::DispatchView::EXECUTE;
            refreshDispatchView();
            updateContextPanelVisibility(hwnd);
            showResult(output);
            break;

        case ID_ORDER_ADD:
        {
            b = comboNodeId(g_orderDestinationCombo);
            if (!parseIntControl(g_orderFormInputs[0], a) ||
                !parseDoubleControl(g_orderFormInputs[1], c) ||
                !parseDoubleControl(g_orderFormInputs[2], d) ||
                !parseDoubleControl(g_orderFormInputs[3], e) || a <= 0 || b <= 0 || c <= 0 ||
                d > e)
            {
                const std::string message =
                    "Enter a valid order ID, destination, positive quantity and time window.";
                SetWindowTextA(g_orderFormMessage, message.c_str());
                break;
            }

            const bool requestReplan =
                g_orderReplanCheck &&
                SendMessageA(g_orderReplanCheck, BM_GETCHECK, 0, 0) == BST_CHECKED;
            const bool inserted = executeUrgentOrderTransaction(
                hwnd, a, b, c, d, e, requestReplan, output);
            SetWindowTextA(g_orderFormMessage, formatOutput(output).c_str());
            if (inserted)
                SetWindowTextA(g_orderFormMessage, "Urgent order inserted successfully.");
            break;
        }

        case ID_ADVANCE_DELIVERY:
            if (!GuiState::canAdvanceFullDelivery(
                    g_lastPlanMode, g_graph->getVehicleExecutionState().active,
                    g_graph->getLastDeliveryRoute()))
            {
                showResult("Advance Delivery is unavailable because there is no active, "
                           "complete full-delivery route.");
                break;
            }
            output = captureOutput([&] { g_graph->advanceDelivery(); });
            g_pendingTrafficImpact = PendingTrafficImpact();
            clearRouteNotice();
            g_lastPlanMode = GuiState::planModeAfterAdvance(
                g_graph->getVehicleExecutionState().active,
                g_graph->getLastDeliveryRoute());
            if (!g_graph->getLastDeliveryRoute().schedule.empty())
            {
                g_shellState.selectedDispatchStopIndex = std::clamp(
                    g_graph->getVehicleExecutionState().nextVisitIndex, 0,
                    static_cast<int>(g_graph->getLastDeliveryRoute().schedule.size()) - 1);
            }
            refreshDispatchView();
            showResult(output);
            break;

        case ID_RESET_VEHICLE_STATE:
            output = captureOutput([&] { g_graph->resetDeliveryExecution(); });
            g_lastPlanMode = LastPlanMode::NONE;
            g_trafficComparison = TrafficComparisonSnapshot();
            g_pendingTrafficImpact = PendingTrafficImpact();
            g_routeViewMode = RouteViewMode::PLAN;
            clearRouteNotice();
            g_shellState.selectedDispatchStopIndex = 0;
            refreshDispatchView();
            showResult(output + "\n" + g_graph->getVehicleExecutionSummary());
            break;

        case ID_SIMULATE_TRAFFIC:
            simulateTrafficAndRefresh(false);
            break;

        case ID_TRAFFIC_REPLAN:
            replanPendingTrafficRoute();
            break;

        case ID_ROUTE_HISTORY_COMPARE:
            compareCheckedRouteHistory();
            break;

        case ID_ZOOM_IN:
            zoomCanvas(g_canvas, 1.25);
            break;

        case ID_ZOOM_OUT:
            zoomCanvas(g_canvas, 0.8);
            break;

        case ID_RESET_VIEW:
            resetCanvasView(g_canvas);
            break;

        case ID_MATRIX:
            output = captureOutput([&] { g_graph->displayMatrix(); });
            output = formatAdjacencyMatrixForDisplay();
            showDiagnosticResult(output);
            showResult(output);
            break;

        case ID_SHOW_NODES:
            output = captureOutput([&] { g_graph->displayNodes(); });
            showDiagnosticResult(output);
            showResult(output);
            break;

        }
        InvalidateRect(g_canvas, nullptr, TRUE);
        refreshShellState(hwnd);
    }
    catch (const std::exception& ex)
    {
        MessageBoxA(hwnd, ex.what(), "Unexpected error", MB_OK | MB_ICONERROR);
    }
    catch (...)
    {
        MessageBoxA(hwnd, "An unexpected error occurred.", "Error", MB_OK | MB_ICONERROR);
    }
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_PAINT:
    {
        PAINTSTRUCT paint = {};
        HDC dc = BeginPaint(hwnd, &paint);
        paintShell(hwnd, dc);
        EndPaint(hwnd, &paint);
        return 0;
    }

    case WM_ERASEBKGND:
        return 1;

    case WM_DRAWITEM:
    {
        const DRAWITEMSTRUCT* item = reinterpret_cast<const DRAWITEMSTRUCT*>(lParam);
        if (item && item->CtlType == ODT_BUTTON)
            drawOwnerButton(*item);
        return TRUE;
    }

    case WM_CTLCOLORSTATIC:
    {
        HDC dc = reinterpret_cast<HDC>(wParam);
        const HWND control = reinterpret_cast<HWND>(lParam);
        if (control == g_result || control == g_inspectorText || control == g_nodeDetails ||
            control == g_roadDetails || control == g_diagnosticsOutput ||
            control == g_routingOutput || control == g_orderDetails ||
            control == g_orderFormMessage || control == g_dispatchPlanOutput ||
            control == g_dispatchSummary || control == g_dispatchStopDetails ||
            control == g_routeHistoryDetails ||
            control == g_trafficSummary || control == g_trafficDetails ||
            control == g_trafficComparisonOutput)
        {
            SetBkMode(dc, OPAQUE);
            SetBkColor(dc, RGB(255, 255, 255));
        }
        else
        {
            SetBkMode(dc, TRANSPARENT);
        }
        SetTextColor(dc, RGB(38, 50, 63));
        return reinterpret_cast<LRESULT>(GetStockObject(WHITE_BRUSH));
    }

    case WM_CTLCOLOREDIT:
        SetBkColor(reinterpret_cast<HDC>(wParam), RGB(255, 255, 255));
        SetTextColor(reinterpret_cast<HDC>(wParam), RGB(38, 50, 63));
        return reinterpret_cast<LRESULT>(GetStockObject(WHITE_BRUSH));

    case WM_NOTIFY:
    {
        const NMHDR* header = reinterpret_cast<const NMHDR*>(lParam);
        if (header && header->idFrom == ID_TRAFFIC_LIST && header->code == LVN_ITEMCHANGED)
        {
            const NMLISTVIEW* change = reinterpret_cast<const NMLISTVIEW*>(lParam);
            if ((change->uNewState & LVIS_SELECTED) != 0 && change->iItem >= 0)
            {
                LVITEMA item = {};
                item.mask = LVIF_PARAM;
                item.iItem = change->iItem;
                if (ListView_GetItem(g_trafficList, &item))
                {
                    const size_t index = static_cast<size_t>(item.lParam);
                    if (index < g_trafficRows.size())
                    {
                        g_shellState.selectedTrafficRoadFrom = g_trafficRows[index].from;
                        g_shellState.selectedTrafficRoadTo = g_trafficRows[index].to;
                    }
                }
                refreshTrafficDetails();
            }
            return 0;
        }
        if (header && header->idFrom == ID_DISPATCH_SCHEDULE &&
            header->code == LVN_ITEMCHANGED)
        {
            const NMLISTVIEW* change = reinterpret_cast<const NMLISTVIEW*>(lParam);
            if ((change->uNewState & LVIS_SELECTED) != 0 && change->iItem >= 0)
            {
                g_shellState.selectedDispatchStopIndex = change->iItem;
                refreshDispatchStopDetails();
            }
            return 0;
        }
        if (header && header->idFrom == ID_ROUTE_HISTORY_LIST &&
            header->code == LVN_ITEMCHANGED)
        {
            const NMLISTVIEW* change = reinterpret_cast<const NMLISTVIEW*>(lParam);
            if ((change->uNewState & LVIS_SELECTED) != 0 && change->iItem >= 0)
            {
                LVITEMA item = {};
                item.mask = LVIF_PARAM;
                item.iItem = change->iItem;
                if (ListView_GetItem(g_routeHistoryList, &item))
                {
                    g_selectedRouteHistoryIndex = static_cast<int>(item.lParam);
                    refreshRouteHistoryDetails();
                }
            }
            return 0;
        }
        if (header && header->idFrom == ID_ORDER_LIST && header->code == LVN_ITEMCHANGED)
        {
            const NMLISTVIEW* change = reinterpret_cast<const NMLISTVIEW*>(lParam);
            if ((change->uNewState & LVIS_SELECTED) != 0 && change->iItem >= 0)
            {
                LVITEMA item = {};
                item.mask = LVIF_PARAM;
                item.iItem = change->iItem;
                if (ListView_GetItem(g_orderList, &item))
                {
                    const size_t index = static_cast<size_t>(item.lParam);
                    if (index < g_orderRows.size())
                        g_shellState.selectedOrderId = g_orderRows[index].id;
                }
                refreshOrderInspector();
            }
            return 0;
        }
        if (header && header->idFrom == ID_ROAD_LIST && header->code == LVN_ITEMCHANGED)
        {
            const NMLISTVIEW* change = reinterpret_cast<const NMLISTVIEW*>(lParam);
            if ((change->uNewState & LVIS_SELECTED) != 0 && change->iItem >= 0)
            {
                LVITEMA item = {};
                item.mask = LVIF_PARAM;
                item.iItem = change->iItem;
                if (ListView_GetItem(g_roadList, &item))
                {
                    const size_t index = static_cast<size_t>(item.lParam);
                    if (index < g_roadRows.size())
                    {
                        g_shellState.selectedRoadFrom = g_roadRows[index].from;
                        g_shellState.selectedRoadTo = g_roadRows[index].to;
                    }
                }
                refreshRoadInspector();
            }
            return 0;
        }
        if (header && header->idFrom == ID_NODE_LIST && header->code == LVN_ITEMCHANGED)
        {
            const NMLISTVIEW* change = reinterpret_cast<const NMLISTVIEW*>(lParam);
            if ((change->uNewState & LVIS_SELECTED) != 0 && change->iItem >= 0)
            {
                LVITEMA item = {};
                item.mask = LVIF_PARAM;
                item.iItem = change->iItem;
                if (ListView_GetItem(g_nodeList, &item))
                    g_shellState.selectedNodeId = static_cast<int>(item.lParam);
                refreshNodeInspector();
                if (g_canvas)
                    InvalidateRect(g_canvas, nullptr, TRUE);
            }
            return 0;
        }
        break;
    }

    case WM_COMMAND:
        if (HIWORD(wParam) == BN_CLICKED)
        {
            const int command = LOWORD(wParam);
            if (handleShellCommand(hwnd, command))
                return 0;
            if (command == ID_CLEAR_OUTPUT)
            {
                SetWindowTextA(g_result, "");
                return 0;
            }
            handleCommand(hwnd, command);
            return 0;
        }
        break;

    case WM_GETMINMAXINFO:
    {
        MINMAXINFO* limits = reinterpret_cast<MINMAXINFO*>(lParam);
        limits->ptMinTrackSize.x = 1200;
        limits->ptMinTrackSize.y = 820;
        return 0;
    }

    case WM_SIZE:
        if (wParam != SIZE_MINIMIZED && g_canvas && g_result)
        {
            applyUiLayout(hwnd);
        }
        return 0;

    case WM_TIMER:
        if (wParam == ID_TRAFFIC_TIMER)
        {
            if (g_trafficAutoUpdateEnabled && !g_demoScenarioActive)
                simulateTrafficAndRefresh(true);
            return 0;
        }
        break;

    case WM_DESTROY:
        KillTimer(hwnd, ID_TRAFFIC_TIMER);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, message, wParam, lParam);
}
} // namespace

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int showCommand)
{
    INITCOMMONCONTROLSEX commonControls = {};
    commonControls.dwSize = sizeof(commonControls);
    commonControls.dwICC = ICC_LISTVIEW_CLASSES;
    if (!InitCommonControlsEx(&commonControls))
        return 1;

    g_graph = std::make_unique<Graph>();

    bool loaded = false;
    const std::string loadMessage =
        captureOutput([&] { loaded = g_graph->loadFromFile("data/logistics.txt"); });
    if (!loaded)
    {
        MessageBoxA(nullptr,
                    loadMessage.empty() ? "Could not load data/logistics.txt."
                                        : loadMessage.c_str(),
                    "Startup error", MB_OK | MB_ICONERROR);
        return 1;
    }

    WNDCLASSA windowClass = {};
    windowClass.lpfnWndProc = WindowProc;
    windowClass.hInstance = instance;
    windowClass.lpszClassName = CLASS_NAME;
    windowClass.hCursor = LoadCursor(nullptr, IDC_ARROW);
    windowClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);

    if (!RegisterClassA(&windowClass))
        return 1;

    WNDCLASSA canvasClass = {};
    canvasClass.style = CS_HREDRAW | CS_VREDRAW;
    canvasClass.lpfnWndProc = GraphCanvasProc;
    canvasClass.hInstance = instance;
    canvasClass.lpszClassName = CANVAS_CLASS_NAME;
    canvasClass.hCursor = LoadCursor(nullptr, IDC_ARROW);
    canvasClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);

    if (!RegisterClassA(&canvasClass))
        return 1;

    HWND hwnd = CreateWindowExA(WS_EX_CONTROLPARENT, CLASS_NAME,
                                "E-Commerce Logistics Path Planning",
                                WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                                CW_USEDEFAULT, CW_USEDEFAULT, 1400, 900, nullptr, nullptr, instance,
                                nullptr);
    if (!hwnd)
        return 1;

    const char* navigationLabels[] = {"Overview", "Network", "Routing",
                                      "Orders",   "Dispatch", "Traffic"};
    const int navigationIds[] = {ID_NAV_OVERVIEW, ID_NAV_NETWORK, ID_NAV_ROUTING,
                                 ID_NAV_ORDERS,   ID_NAV_DISPATCH, ID_NAV_TRAFFIC};
    for (int i = 0; i < 6; ++i)
    {
        g_navButtons[i] =
            createOwnerButton(hwnd, instance, navigationLabels[i], navigationIds[i], 8, 64, 160, 36);
    }

    g_inspectorContextButton =
        createOwnerButton(hwnd, instance, "Inspector", ID_INSPECTOR_CONTEXT, 0, 0, 150, 28);
    g_inspectorTitle =
        CreateWindowA("STATIC", "Overview", WS_CHILD | WS_VISIBLE, 0, 0, 300, 24, hwnd,
                      reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_INSPECTOR_TITLE)), instance,
                      nullptr);
    g_inspectorText = CreateWindowExA(
        WS_EX_CLIENTEDGE, "EDIT", "",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_MULTILINE | ES_READONLY | WS_VSCROLL, 0, 0, 300,
        400, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_INSPECTOR_CONTENT)), instance,
        nullptr);
    g_mapButtons[0] = createButton(hwnd, instance, "Zoom In", ID_ZOOM_IN, 0, 0, 78);
    g_mapButtons[1] = createButton(hwnd, instance, "Zoom Out", ID_ZOOM_OUT, 0, 0, 78);
    g_mapButtons[2] = createButton(hwnd, instance, "Reset View", ID_RESET_VIEW, 0, 0, 92);
    g_routeViewButtons[0] =
        createOwnerButton(hwnd, instance, "Plan", ID_ROUTE_VIEW_PLAN, 0, 0, 58, 28);
    g_routeViewButtons[1] =
        createOwnerButton(hwnd, instance, "Before", ID_ROUTE_VIEW_BEFORE, 0, 0, 64, 28);
    g_routeViewButtons[2] =
        createOwnerButton(hwnd, instance, "Diff", ID_ROUTE_VIEW_DIFF, 0, 0, 52, 28);
    g_routeViewButtons[3] =
        createOwnerButton(hwnd, instance, "After", ID_ROUTE_VIEW_AFTER, 0, 0, 56, 28);
    g_trafficReplanButton =
        createButton(hwnd, instance, "Replan", ID_TRAFFIC_REPLAN, 0, 0, 80);
    g_noticeDismissButton =
        createButton(hwnd, instance, "Dismiss", ID_NOTICE_DISMISS, 0, 0, 58);
    ShowWindow(g_noticeDismissButton, SW_HIDE);

    g_networkNodesTab =
        createOwnerButton(hwnd, instance, "Nodes", ID_NETWORK_NODES, 0, 0, 90, 26);
    g_networkRoadsTab =
        createOwnerButton(hwnd, instance, "Roads", ID_NETWORK_ROADS, 0, 0, 90, 26);
    g_networkDiagnosticsTab =
        createOwnerButton(hwnd, instance, "Diagnostics", ID_NETWORK_DIAGNOSTICS, 0, 0, 90, 26);
    trackNodeControl(g_networkNodesTab);
    trackNodeControl(g_networkRoadsTab);
    trackNodeControl(g_networkDiagnosticsTab);

    g_nodeListViewButton =
        createOwnerButton(hwnd, instance, "List", ID_NODE_VIEW_LIST, 0, 0, 150, 28);
    g_nodeAddViewButton =
        createOwnerButton(hwnd, instance, "Add Node", ID_NODE_VIEW_ADD, 0, 0, 150, 28);
    trackNodeControl(g_nodeListViewButton);
    trackNodeControl(g_nodeAddViewButton);

    g_nodeList = CreateWindowExA(
        WS_EX_CLIENTEDGE, WC_LISTVIEWA, "",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL |
            LVS_SHOWSELALWAYS | WS_VSCROLL,
        0, 0, 300, 210, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_NODE_LIST)),
        instance, nullptr);
    ListView_SetExtendedListViewStyle(g_nodeList, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    LVCOLUMNA column = {};
    column.mask = LVCF_TEXT | LVCF_WIDTH;
    column.pszText = const_cast<char*>("ID");
    column.cx = 54;
    ListView_InsertColumn(g_nodeList, 0, &column);
    column.pszText = const_cast<char*>("Name");
    column.cx = 140;
    ListView_InsertColumn(g_nodeList, 1, &column);
    column.pszText = const_cast<char*>("Type");
    column.cx = 110;
    ListView_InsertColumn(g_nodeList, 2, &column);
    trackNodeControl(g_nodeList);

    g_nodeDetails = CreateWindowExA(
        WS_EX_CLIENTEDGE, "EDIT", "No node selected.",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_MULTILINE | ES_READONLY | WS_VSCROLL, 0, 0, 300,
        176, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_NODE_DETAILS)), instance,
        nullptr);
    trackNodeControl(g_nodeDetails);
    g_nodeDeleteButton = createButton(hwnd, instance, "Delete Selected Node", ID_NODE_DELETE, 0, 0,
                                      300);
    trackNodeControl(g_nodeDeleteButton);

    const char* nodeFormLabels[] = {"Node ID", "Name", "Type", "X", "Y"};
    for (int i = 0; i < 5; ++i)
    {
        g_nodeFormLabels[i] = createLabel(hwnd, instance, nodeFormLabels[i], 0, 0, 90);
        trackNodeControl(g_nodeFormLabels[i]);
    }
    for (int i = 0; i < 5; ++i)
    {
        if (i == 2)
        {
            g_nodeTypeCombo = CreateWindowExA(
                WS_EX_CLIENTEDGE, "COMBOBOX", "",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL, 0, 0, 210, 130,
                hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_NODE_TYPE)), instance,
                nullptr);
            SendMessageA(g_nodeTypeCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>("WAREHOUSE"));
            SendMessageA(g_nodeTypeCombo, CB_ADDSTRING, 0,
                         reinterpret_cast<LPARAM>("DELIVERY_POINT"));
            SendMessageA(g_nodeTypeCombo, CB_ADDSTRING, 0,
                         reinterpret_cast<LPARAM>("TRANSFER_STATION"));
            SendMessageA(g_nodeTypeCombo, CB_SETCURSEL, 1, 0);
            g_nodeFormInputs[i] = g_nodeTypeCombo;
        }
        else
        {
            g_nodeFormInputs[i] = createInput(hwnd, instance, ID_NODE_ID + i, 0, 0, 210);
        }
        trackNodeControl(g_nodeFormInputs[i]);
    }
    g_nodeAddButton = createButton(hwnd, instance, "Add Node", ID_NODE_ADD, 0, 0, 300);
    trackNodeControl(g_nodeAddButton);
    g_nodeFormMessage = createLabel(hwnd, instance, "", 0, 0, 300);
    trackNodeControl(g_nodeFormMessage);

    g_roadListViewButton =
        createOwnerButton(hwnd, instance, "List", ID_ROAD_VIEW_LIST, 0, 0, 150, 28);
    g_roadAddViewButton =
        createOwnerButton(hwnd, instance, "Add Road", ID_ROAD_VIEW_ADD, 0, 0, 150, 28);
    trackRoadControl(g_roadListViewButton);
    trackRoadControl(g_roadAddViewButton);

    g_roadList = CreateWindowExA(
        WS_EX_CLIENTEDGE, WC_LISTVIEWA, "",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL |
            LVS_SHOWSELALWAYS | WS_VSCROLL,
        0, 0, 300, 210, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_ROAD_LIST)),
        instance, nullptr);
    ListView_SetExtendedListViewStyle(g_roadList, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    LVCOLUMNA roadColumn = {};
    roadColumn.mask = LVCF_TEXT | LVCF_WIDTH;
    roadColumn.pszText = const_cast<char*>("Route");
    roadColumn.cx = 105;
    ListView_InsertColumn(g_roadList, 0, &roadColumn);
    roadColumn.pszText = const_cast<char*>("Distance");
    roadColumn.cx = 65;
    ListView_InsertColumn(g_roadList, 1, &roadColumn);
    roadColumn.pszText = const_cast<char*>("Time");
    roadColumn.cx = 50;
    ListView_InsertColumn(g_roadList, 2, &roadColumn);
    roadColumn.pszText = const_cast<char*>("Status");
    roadColumn.cx = 80;
    ListView_InsertColumn(g_roadList, 3, &roadColumn);
    trackRoadControl(g_roadList);

    g_roadDetails = CreateWindowExA(
        WS_EX_CLIENTEDGE, "EDIT", "No road selected.",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_MULTILINE | ES_READONLY | WS_VSCROLL, 0, 0, 300,
        176, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_ROAD_DETAILS)), instance,
        nullptr);
    trackRoadControl(g_roadDetails);
    g_roadDeleteButton =
        createButton(hwnd, instance, "Delete Selected Road", ID_ROAD_DELETE, 0, 0, 300);
    trackRoadControl(g_roadDeleteButton);

    const char* roadFormLabels[] = {"From", "To", "Time", "Distance", "Cost"};
    for (int i = 0; i < 5; ++i)
    {
        g_roadFormLabels[i] = createLabel(hwnd, instance, roadFormLabels[i], 0, 0, 90);
        trackRoadControl(g_roadFormLabels[i]);
    }

    g_roadFromCombo = CreateWindowExA(
        WS_EX_CLIENTEDGE, "COMBOBOX", "",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL, 0, 0, 210, 150, hwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_ROAD_FROM)), instance, nullptr);
    g_roadToCombo = CreateWindowExA(
        WS_EX_CLIENTEDGE, "COMBOBOX", "",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL, 0, 0, 210, 150, hwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_ROAD_TO)), instance, nullptr);
    trackRoadControl(g_roadFromCombo);
    trackRoadControl(g_roadToCombo);
    g_roadFormInputs[0] = createInput(hwnd, instance, ID_ROAD_TIME, 0, 0, 210);
    g_roadFormInputs[1] = createInput(hwnd, instance, ID_ROAD_DISTANCE, 0, 0, 210);
    g_roadFormInputs[2] = createInput(hwnd, instance, ID_ROAD_COST, 0, 0, 210);
    for (HWND input : g_roadFormInputs)
        trackRoadControl(input);
    g_roadAddButton = createButton(hwnd, instance, "Add Road", ID_ROAD_ADD, 0, 0, 300);
    trackRoadControl(g_roadAddButton);
    g_roadFormMessage = createLabel(hwnd, instance, "", 0, 0, 300);
    trackRoadControl(g_roadFormMessage);

    g_diagnosticsOutput = CreateWindowExA(
        WS_EX_CLIENTEDGE, "EDIT",
        "Run Adjacency Matrix or Adjacency List to view the result here.",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_MULTILINE | ES_AUTOVSCROLL | ES_AUTOHSCROLL |
            ES_READONLY | WS_VSCROLL | WS_HSCROLL,
        0, 0, 300, 400, hwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_DIAGNOSTICS_OUTPUT)), instance, nullptr);
    SendMessageA(g_diagnosticsOutput, WM_SETFONT,
                 reinterpret_cast<WPARAM>(GetStockObject(ANSI_FIXED_FONT)), TRUE);

    g_routingOutput = CreateWindowExA(
        WS_EX_CLIENTEDGE, "EDIT", "Run a routing query to view the result here.",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY |
            WS_VSCROLL,
        0, 0, 300, 400, hwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_ROUTING_OUTPUT)), instance, nullptr);
    SendMessageA(g_routingOutput, WM_SETFONT,
                 reinterpret_cast<WPARAM>(GetStockObject(ANSI_FIXED_FONT)), TRUE);

    g_routingStartLabel = createLabel(hwnd, instance, "Start", 0, 0, 44);
    g_routingEndLabel = createLabel(hwnd, instance, "End", 0, 0, 44);
    g_routingStartCombo = CreateWindowExA(
        WS_EX_CLIENTEDGE, "COMBOBOX", "",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL, 0, 0, 250, 150,
        hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_ROUTING_START)), instance,
        nullptr);
    g_routingEndCombo = CreateWindowExA(
        WS_EX_CLIENTEDGE, "COMBOBOX", "",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL, 0, 0, 250, 150,
        hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_ROUTING_END)), instance,
        nullptr);
    g_routingSwapButton =
        createButton(hwnd, instance, "Swap Start / End", ID_ROUTING_SWAP, 0, 0, 300);
    trackRoutingControl(g_routingStartLabel);
    trackRoutingControl(g_routingEndLabel);
    trackRoutingControl(g_routingStartCombo);
    trackRoutingControl(g_routingEndCombo);
    trackRoutingControl(g_routingSwapButton);

    g_orderListViewButton =
        createOwnerButton(hwnd, instance, "List", ID_ORDER_VIEW_LIST, 0, 0, 150, 28);
    g_orderAddViewButton =
        createOwnerButton(hwnd, instance, "Add Urgent", ID_ORDER_VIEW_ADD, 0, 0, 150, 28);
    trackOrderControl(g_orderListViewButton);
    trackOrderControl(g_orderAddViewButton);

    g_orderList = CreateWindowExA(
        WS_EX_CLIENTEDGE, WC_LISTVIEWA, "",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL |
            LVS_SHOWSELALWAYS | WS_VSCROLL,
        0, 0, 300, 210, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_ORDER_LIST)),
        instance, nullptr);
    ListView_SetExtendedListViewStyle(g_orderList, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    LVCOLUMNA orderColumn = {};
    orderColumn.mask = LVCF_TEXT | LVCF_WIDTH;
    orderColumn.pszText = const_cast<char*>("ID");
    orderColumn.cx = 55;
    ListView_InsertColumn(g_orderList, 0, &orderColumn);
    orderColumn.pszText = const_cast<char*>("Dest");
    orderColumn.cx = 75;
    ListView_InsertColumn(g_orderList, 1, &orderColumn);
    orderColumn.pszText = const_cast<char*>("Urgent");
    orderColumn.cx = 75;
    ListView_InsertColumn(g_orderList, 2, &orderColumn);
    orderColumn.pszText = const_cast<char*>("Route Status");
    orderColumn.cx = 95;
    ListView_InsertColumn(g_orderList, 3, &orderColumn);
    trackOrderControl(g_orderList);

    g_orderDetails = CreateWindowExA(
        WS_EX_CLIENTEDGE, "EDIT", "No order selected.",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_MULTILINE | ES_READONLY | WS_VSCROLL, 0, 0, 300,
        176, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_ORDER_DETAILS)), instance,
        nullptr);
    trackOrderControl(g_orderDetails);

    const char* orderFormLabels[] =
        {"Order ID", "Destination", "Quantity", "Earliest (h)", "Latest (h)"};
    for (int i = 0; i < 5; ++i)
    {
        g_orderFormLabels[i] = createLabel(hwnd, instance, orderFormLabels[i], 0, 0, 90);
        trackOrderControl(g_orderFormLabels[i]);
    }
    g_orderDestinationCombo = CreateWindowExA(
        WS_EX_CLIENTEDGE, "COMBOBOX", "",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL, 0, 0, 210, 150,
        hwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_ORDER_DESTINATION)), instance, nullptr);
    trackOrderControl(g_orderDestinationCombo);

    g_orderFormInputs[0] = createInput(hwnd, instance, ID_ORDER_ID, 0, 0, 210);
    g_orderFormInputs[1] = createInput(hwnd, instance, ID_ORDER_QUANTITY, 0, 0, 210);
    g_orderFormInputs[2] = createInput(hwnd, instance, ID_ORDER_EARLIEST, 0, 0, 210);
    g_orderFormInputs[3] = createInput(hwnd, instance, ID_ORDER_LATEST, 0, 0, 210);
    for (HWND input : g_orderFormInputs)
        trackOrderControl(input);

    g_orderStatusLabel = createLabel(hwnd, instance, "", 0, 0, 300);
    trackOrderControl(g_orderStatusLabel);
    g_orderReplanCheck = CreateWindowA(
        "BUTTON", "Replan active route after adding",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 0, 0, 300, 22, hwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_ORDER_REPLAN_CHECK)), instance, nullptr);
    SendMessageA(g_orderReplanCheck, BM_SETCHECK, BST_CHECKED, 0);
    trackOrderControl(g_orderReplanCheck);
    g_orderAddButton = createButton(hwnd, instance, "Insert Urgent Order", ID_ORDER_ADD, 0, 0,
                                    300);
    trackOrderControl(g_orderAddButton);
    g_orderFormMessage = CreateWindowExA(
        WS_EX_CLIENTEDGE, "EDIT", "",
        WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | WS_VSCROLL, 0, 0, 300, 140, hwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_ORDER_MESSAGE)), instance, nullptr);
    trackOrderControl(g_orderFormMessage);

    g_dispatchPlanViewButton =
        createOwnerButton(hwnd, instance, "Plan", ID_DISPATCH_VIEW_PLAN, 0, 0, 150, 28);
    g_dispatchExecuteViewButton =
        createOwnerButton(hwnd, instance, "Execute", ID_DISPATCH_VIEW_EXECUTE, 0, 0, 150, 28);
    g_dispatchHistoryViewButton =
        createOwnerButton(hwnd, instance, "History", ID_DISPATCH_VIEW_HISTORY, 0, 0, 100, 28);
    trackDispatchControl(g_dispatchPlanViewButton);
    trackDispatchControl(g_dispatchExecuteViewButton);
    trackDispatchControl(g_dispatchHistoryViewButton);

    g_dispatchWarehouseLabel = createLabel(hwnd, instance, "Warehouse", 0, 0, 90);
    g_dispatchWarehouseCombo = CreateWindowExA(
        WS_EX_CLIENTEDGE, "COMBOBOX", "",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL, 0, 0, 210, 150,
        hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_DISPATCH_WAREHOUSE)), instance,
        nullptr);
    g_dispatchPlanStatus = createLabel(hwnd, instance, "", 0, 0, 300);
    g_dispatchPlanOutput = CreateWindowExA(
        WS_EX_CLIENTEDGE, "EDIT", "Select a warehouse and planning strategy.",
        WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY | WS_VSCROLL, 0, 0,
        300, 300, hwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_DISPATCH_PLAN_OUTPUT)), instance,
        nullptr);
    SendMessageA(g_dispatchPlanOutput, WM_SETFONT,
                 reinterpret_cast<WPARAM>(GetStockObject(ANSI_FIXED_FONT)), TRUE);

    g_dispatchSummary = CreateWindowExA(
        WS_EX_CLIENTEDGE, "EDIT", "",
        WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | WS_VSCROLL, 0, 0, 300, 80, hwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_DISPATCH_SUMMARY)), instance, nullptr);
    SendMessageA(g_dispatchSummary, WM_SETFONT,
                 reinterpret_cast<WPARAM>(GetStockObject(ANSI_FIXED_FONT)), TRUE);

    g_dispatchSchedule = CreateWindowExA(
        WS_EX_CLIENTEDGE, WC_LISTVIEWA, "",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL |
            LVS_SHOWSELALWAYS | WS_VSCROLL,
        0, 0, 300, 170, hwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_DISPATCH_SCHEDULE)), instance, nullptr);
    ListView_SetExtendedListViewStyle(g_dispatchSchedule,
                                      LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    LVCOLUMNA dispatchColumn = {};
    dispatchColumn.mask = LVCF_TEXT | LVCF_WIDTH;
    dispatchColumn.pszText = const_cast<char*>("#");
    dispatchColumn.cx = 32;
    ListView_InsertColumn(g_dispatchSchedule, 0, &dispatchColumn);
    dispatchColumn.pszText = const_cast<char*>("Order");
    dispatchColumn.cx = 60;
    ListView_InsertColumn(g_dispatchSchedule, 1, &dispatchColumn);
    dispatchColumn.pszText = const_cast<char*>("Dest");
    dispatchColumn.cx = 50;
    ListView_InsertColumn(g_dispatchSchedule, 2, &dispatchColumn);
    dispatchColumn.pszText = const_cast<char*>("Arrival");
    dispatchColumn.cx = 70;
    ListView_InsertColumn(g_dispatchSchedule, 3, &dispatchColumn);
    dispatchColumn.pszText = const_cast<char*>("Status");
    dispatchColumn.cx = 78;
    ListView_InsertColumn(g_dispatchSchedule, 4, &dispatchColumn);
    trackDispatchControl(g_dispatchSchedule);

    g_dispatchStopDetails = CreateWindowExA(
        WS_EX_CLIENTEDGE, "EDIT", "No delivery stop selected.",
        WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | WS_VSCROLL, 0, 0, 300, 140, hwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_DISPATCH_STOP_DETAILS)), instance,
        nullptr);
    SendMessageA(g_dispatchStopDetails, WM_SETFONT,
                 reinterpret_cast<WPARAM>(GetStockObject(ANSI_FIXED_FONT)), TRUE);

    g_routeHistoryList = CreateWindowExA(
        WS_EX_CLIENTEDGE, WC_LISTVIEWA, "",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS |
            WS_VSCROLL,
        0, 0, 300, 238, hwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_ROUTE_HISTORY_LIST)), instance, nullptr);
    ListView_SetExtendedListViewStyle(g_routeHistoryList,
                                      LVS_EX_FULLROWSELECT | LVS_EX_CHECKBOXES |
                                          LVS_EX_DOUBLEBUFFER);
    LVCOLUMNA historyColumn = {};
    historyColumn.mask = LVCF_TEXT | LVCF_WIDTH;
    historyColumn.pszText = const_cast<char*>("Ver");
    historyColumn.cx = 46;
    ListView_InsertColumn(g_routeHistoryList, 0, &historyColumn);
    historyColumn.pszText = const_cast<char*>("Trigger");
    historyColumn.cx = 154;
    ListView_InsertColumn(g_routeHistoryList, 1, &historyColumn);
    historyColumn.pszText = const_cast<char*>("Result");
    historyColumn.cx = 96;
    ListView_InsertColumn(g_routeHistoryList, 2, &historyColumn);

    g_routeHistoryDetails = CreateWindowExA(
        WS_EX_CLIENTEDGE, "EDIT", "No route revision selected.",
        WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | WS_VSCROLL, 0, 0, 300, 118, hwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_ROUTE_HISTORY_DETAILS)), instance,
        nullptr);
    SendMessageA(g_routeHistoryDetails, WM_SETFONT,
                 reinterpret_cast<WPARAM>(GetStockObject(ANSI_FIXED_FONT)), TRUE);
    g_routeHistoryCompareButton = createButton(
        hwnd, instance, "Compare Checked Versions", ID_ROUTE_HISTORY_COMPARE, 0, 0, 300);
    trackDispatchControl(g_routeHistoryList);
    trackDispatchControl(g_routeHistoryDetails);
    trackDispatchControl(g_routeHistoryCompareButton);
    trackDispatchControl(g_dispatchWarehouseLabel);
    trackDispatchControl(g_dispatchWarehouseCombo);
    trackDispatchControl(g_dispatchPlanStatus);
    trackDispatchControl(g_dispatchPlanOutput);
    trackDispatchControl(g_dispatchSummary);
    trackDispatchControl(g_dispatchStopDetails);

    g_trafficSummary = CreateWindowExA(
        WS_EX_CLIENTEDGE, "EDIT", "",
        WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | WS_VSCROLL, 0, 0, 300, 76, hwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_TRAFFIC_SUMMARY)), instance, nullptr);
    SendMessageA(g_trafficSummary, WM_SETFONT,
                 reinterpret_cast<WPARAM>(GetStockObject(ANSI_FIXED_FONT)), TRUE);
    trackTrafficControl(g_trafficSummary);

    g_trafficList = CreateWindowExA(
        WS_EX_CLIENTEDGE, WC_LISTVIEWA, "",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL |
            LVS_SHOWSELALWAYS | WS_VSCROLL,
        0, 0, 300, 170, hwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_TRAFFIC_LIST)), instance, nullptr);
    ListView_SetExtendedListViewStyle(g_trafficList,
                                      LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    LVCOLUMNA trafficColumn = {};
    trafficColumn.mask = LVCF_TEXT | LVCF_WIDTH;
    trafficColumn.pszText = const_cast<char*>("Route");
    trafficColumn.cx = 105;
    ListView_InsertColumn(g_trafficList, 0, &trafficColumn);
    trafficColumn.pszText = const_cast<char*>("Time");
    trafficColumn.cx = 55;
    ListView_InsertColumn(g_trafficList, 1, &trafficColumn);
    trafficColumn.pszText = const_cast<char*>("Delay");
    trafficColumn.cx = 60;
    ListView_InsertColumn(g_trafficList, 2, &trafficColumn);
    trafficColumn.pszText = const_cast<char*>("Status");
    trafficColumn.cx = 90;
    ListView_InsertColumn(g_trafficList, 3, &trafficColumn);
    trackTrafficControl(g_trafficList);

    g_trafficDetails = CreateWindowExA(
        WS_EX_CLIENTEDGE, "EDIT", "No congested road selected.",
        WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | WS_VSCROLL, 0, 0, 300, 130, hwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_TRAFFIC_DETAILS)), instance, nullptr);
    SendMessageA(g_trafficDetails, WM_SETFONT,
                 reinterpret_cast<WPARAM>(GetStockObject(ANSI_FIXED_FONT)), TRUE);
    trackTrafficControl(g_trafficDetails);

    g_trafficAutoStatus = CreateWindowA(
        "BUTTON", "Auto Update: On",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, 0, 300, 28, hwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_TRAFFIC_AUTO_TOGGLE)), instance,
        nullptr);
    trackTrafficControl(g_trafficAutoStatus);

    g_trafficComparisonOutput = CreateWindowExA(
        WS_EX_CLIENTEDGE, "EDIT",
        "Run traffic simulation with an active route to compare routes.",
        WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | WS_VSCROLL, 0, 0, 300, 150, hwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_TRAFFIC_COMPARISON)), instance,
        nullptr);
    SendMessageA(g_trafficComparisonOutput, WM_SETFONT,
                 reinterpret_cast<WPARAM>(GetStockObject(ANSI_FIXED_FONT)), TRUE);
    trackTrafficControl(g_trafficComparisonOutput);

    g_trafficDemoButton = createButton(hwnd, instance, "Run Traffic Demo", ID_TRAFFIC_DEMO, 0, 0,
                                       300);
    g_trafficRestoreButton =
        createButton(hwnd, instance, "Restore Normal Data", ID_TRAFFIC_RESTORE, 0, 0, 300);
    trackTrafficControl(g_trafficDemoButton);
    trackTrafficControl(g_trafficRestoreButton);

    auto addLegacyLabel = [&](const char* text, int width) {
        HWND control = createLabel(hwnd, instance, text, 0, 0, width);
        trackLegacyControl(control);
        return control;
    };
    auto addLegacyButton = [&](const char* text, int id) {
        HWND control = createButton(hwnd, instance, text, id, 0, 0, 147);
        trackLegacyControl(control);
        g_legacyButtons.push_back(control);
        return control;
    };

    g_contextGroupLabel = addLegacyLabel("Path planning", 310);
    addLegacyButton("Distance", ID_SHORTEST);
    addLegacyButton("Lowest Cost", ID_LOWEST_COST);
    addLegacyButton("Fastest Time", ID_FASTEST);
    addLegacyButton("Full (Distance)", ID_FULL_DISTANCE);
    addLegacyButton("Full (Cost)", ID_FULL_COST);
    addLegacyButton("Full (Fastest)", ID_FULL_FASTEST);
    addLegacyButton("Adjacency Matrix", ID_MATRIX);
    addLegacyButton("Adjacency List", ID_SHOW_NODES);
    addLegacyButton("Simulate Traffic", ID_SIMULATE_TRAFFIC);
    addLegacyButton("Advance Delivery", ID_ADVANCE_DELIVERY);
    addLegacyButton("Reset Vehicle", ID_RESET_VEHICLE_STATE);

    g_logToggleButton = createButton(hwnd, instance, "Hide Log", ID_TOGGLE_LOG, 0, 0, 82);
    g_clearOutputButton = createButton(hwnd, instance, "Clear", ID_CLEAR_OUTPUT, 0, 0, 100);
    g_result = CreateWindowExA(
        WS_EX_CLIENTEDGE, "EDIT", loadMessage.c_str(),
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY |
            WS_VSCROLL,
        20, 746, 405, 100, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_RESULT)),
        instance, nullptr);

    g_canvas = CreateWindowExA(
        WS_EX_CLIENTEDGE, CANVAS_CLASS_NAME, "", WS_CHILD | WS_VISIBLE, 455, 20, 920, 820, hwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_GRAPH_CANVAS)), instance, nullptr);

    if (!g_result || !g_canvas || !g_nodeList || !g_nodeTypeCombo || !g_roadList ||
        !g_roadFromCombo || !g_roadToCombo || !g_diagnosticsOutput || !g_routingOutput ||
        !g_routingStartCombo || !g_routingEndCombo || !g_routingSwapButton || !g_orderList ||
        !g_orderDestinationCombo || !g_orderAddButton || !g_orderReplanCheck ||
        !g_dispatchWarehouseCombo ||
        !g_dispatchSchedule || !g_dispatchSummary || !g_dispatchStopDetails ||
        !g_dispatchHistoryViewButton || !g_routeHistoryList || !g_routeHistoryDetails ||
        !g_routeHistoryCompareButton ||
        !g_dispatchPlanOutput || !g_trafficList || !g_trafficSummary ||
        !g_trafficDetails || !g_trafficComparisonOutput || !g_trafficDemoButton ||
        !g_trafficRestoreButton || !g_routeViewButtons[0] || !g_routeViewButtons[1] ||
        !g_routeViewButtons[2] || !g_routeViewButtons[3] || !g_trafficReplanButton ||
        !g_noticeDismissButton)
        return 1;

    showInspectorPage(hwnd, g_shellState.inspectorPage);
    applyTrafficTimerState(hwnd);

    ShowWindow(hwnd, showCommand);
    UpdateWindow(hwnd);

    MSG msg = {};
    while (GetMessageA(&msg, nullptr, 0, 0) > 0)
    {
        if (!IsDialogMessageA(hwnd, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }
    return static_cast<int>(msg.wParam);
}
