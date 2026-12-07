#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include "Graph.h"
#include "GuiState.h"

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

constexpr int ID_FIELD_A = 101;
constexpr int ID_FIELD_B = 102;
constexpr int ID_FIELD_C = 103;
constexpr int ID_FIELD_D = 104;
constexpr int ID_FIELD_E = 105;
constexpr int ID_RESULT = 106;

constexpr int ID_ADD_NODE = 201;
constexpr int ID_DELETE_NODE = 202;
constexpr int ID_ADD_EDGE = 203;
constexpr int ID_DELETE_EDGE = 204;
constexpr int ID_SHORTEST = 205;
constexpr int ID_LOWEST_COST = 206;
constexpr int ID_MATRIX = 207;
constexpr int ID_SHOW_NODES = 208;
constexpr int ID_CLEAR_OUTPUT = 209;
constexpr int ID_FULL_DISTANCE = 210;
constexpr int ID_FULL_COST = 211;
constexpr int ID_INSERT_URGENT = 212;
constexpr int ID_SIMULATE_TRAFFIC = 213;
constexpr int ID_ZOOM_IN = 214;
constexpr int ID_ZOOM_OUT = 215;
constexpr int ID_RESET_VIEW = 216;
constexpr int ID_FASTEST = 217;
constexpr int ID_FULL_FASTEST = 218;
constexpr int ID_ADVANCE_DELIVERY = 219;
constexpr int ID_RESET_VEHICLE_STATE = 220;
constexpr int ID_TRAFFIC_TIMER = 401;
constexpr UINT_PTR TRAFFIC_TIMER_ID = 1;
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
int g_lastStartId = 0;
int g_lastEndId = 0;
int g_lastWarehouseId = 0;
int g_lastStrategy = 1;
int g_highlightedRoadFrom = 0;
int g_highlightedRoadTo = 0;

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


bool parseIntField(HWND parent, int index, int& value)
{
    BOOL translated = FALSE;
    const UINT parsed = GetDlgItemInt(parent, ID_FIELD_A + index, &translated, TRUE);

    if (!translated)
        return false;

    value = static_cast<int>(parsed);
    return true;
}

bool parseDoubleField(HWND parent, int index, double& value)
{
    const std::string text = getText(GetDlgItem(parent, ID_FIELD_A + index));
    if (text.empty())
        return false;

    char* end = nullptr;
    double parsed = std::strtod(text.c_str(), &end);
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
    const std::string formatted = formatOutput(text);
    SetWindowTextA(g_result, formatted.c_str());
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

std::string replanActiveRoute()
{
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
            g_graph->dijkstra(g_lastStartId, g_lastEndId, g_lastStrategy);
        });
    }

    return captureOutput([&] {
        g_graph->replanFullDelivery(g_lastWarehouseId, g_lastStrategy);
    });
}

void simulateTrafficAndRefresh(bool automatic)
{
    if (!g_graph)
        return;

    const std::vector<int> activePath = g_graph->getLastDeliveryRoute().path;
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

    for (size_t i = 0; i + 1 < activePath.size(); ++i)
    {
        const Edge* edge = g_graph->findEdge(activePath[i], activePath[i + 1]);
        if (!edge || edge->trafficStatus != TRAFFIC_CONGESTED)
        {
            if (edge && std::abs(edge->time - previousActivePathTimes[i]) > 1e-9)
                ++changedActiveEdges;
            continue;
        }

        if (std::abs(edge->time - previousActivePathTimes[i]) > 1e-9)
            ++changedActiveEdges;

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
        report << "No active route is available for replanning.\n";
    }
    else if (replanAction == TrafficReplanAction::INVALID)
    {
        report << "Traffic replan skipped: route mode and vehicle execution state are "
                  "inconsistent.\n";
    }
    else if (changedActiveEdges == 0)
    {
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
        report << "Replanning the active "
               << (replanAction == TrafficReplanAction::FULL ? "full delivery" : "direct")
               << " route...\n";
        report << replanActiveRoute();

        if (!g_graph->getLastDeliveryRoute().reachable)
            g_lastPlanMode = LastPlanMode::NONE;
    }

    showResult(report.str());
    InvalidateRect(g_canvas, nullptr, TRUE);
}

void createLabel(HWND parent, HINSTANCE instance, const char* text, int x, int y, int width = 125)
{
    CreateWindowA("STATIC", text, WS_CHILD | WS_VISIBLE, x, y, width, 24, parent, nullptr, instance,
                  nullptr);
}

HWND createInput(HWND parent, HINSTANCE instance, int id, int x, int y, int width = 190,const char* initialText = "")
{
    return CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", initialText, WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, x,
                           y, width, 25, parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                           instance, nullptr);
}

void createButton(HWND parent, HINSTANCE instance, const char* text, int id, int x, int y,
                  int width = 170)
{
    CreateWindowA("BUTTON", text, WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, x, y, width, 34, parent,
                  reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance, nullptr);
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

    HPEN pen = CreatePen(dashed ? PS_DASH : PS_SOLID, dashed ? 1 : width, color);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    MoveToEx(dc, lineStart.x, lineStart.y, nullptr);
    LineTo(dc, lineEnd.x, lineEnd.y);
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
void drawVisitBadge(HDC dc, POINT center, int visitIndex)
{
    constexpr int radius = 11;
    const int badgeX = center.x;
    const int badgeY = center.y;

    HBRUSH brush = CreateSolidBrush(RGB(255, 248, 248));
    HPEN pen = CreatePen(PS_SOLID, 2, RGB(175, 20, 35));
    HGDIOBJ oldBrush = SelectObject(dc, brush);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    Ellipse(dc, badgeX - radius, badgeY - radius, badgeX + radius, badgeY + radius);
    SelectObject(dc, oldPen);
    SelectObject(dc, oldBrush);
    DeleteObject(pen);
    DeleteObject(brush);

    const std::string text = std::to_string(visitIndex);
    RECT label = {badgeX - radius, badgeY - radius, badgeX + radius, badgeY + radius};
    SetTextColor(dc, RGB(155, 20, 35));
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

        for (int i = 0; i < g_graph->getNodeCount(); ++i)
        {
            const Node* from = g_graph->getNodeAt(i);
            const POINT fromPoint = view.map(from->x, from->y);

            for (const Edge* edge = from->firstEdge; edge; edge = edge->next)
            {
                const Node* to = g_graph->getNodeById(edge->to);
                if (!to)
                    continue;

                const bool congested = edge->trafficStatus == TRAFFIC_CONGESTED;
                drawArrow(buffer, fromPoint, view.map(to->x, to->y),
                          congested ? RGB(230, 148, 76) : RGB(166, 177, 190),
                          congested ? 2 : 1);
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
                drawArrow(buffer, fromPoint, toPoint, RGB(255, 255, 255), 8);
                drawArrow(buffer, fromPoint, toPoint, RGB(0, 122, 168), 4);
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

        if (route.reachable && useExecutedRoute)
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
                drawPathPass(route.path, plannedBegin, outboundEnd, RGB(255, 255, 255), 6, false);
                drawPathPass(route.path, plannedBegin, outboundEnd, RGB(45, 105, 180), 2, true);
            }

            const size_t returnBegin = std::max(plannedBegin, outboundEnd);
            if (vehicleState.active && hasDepotReturn && returnBegin < route.path.size())
            {
                drawPathPass(route.path, returnBegin, route.path.size(), RGB(255, 255, 255), 6,
                             false);
                drawPathPass(route.path, returnBegin, route.path.size(), RGB(45, 105, 180), 1,
                             true);
            }

            if (vehicleState.traveledPath.size() > 1)
            {
                drawPathPass(vehicleState.traveledPath, 0, vehicleState.traveledPath.size(),
                             RGB(255, 255, 255), 8, false);
                drawPathPass(vehicleState.traveledPath, 0, vehicleState.traveledPath.size(),
                             RGB(210, 45, 45), 3, false);
            }
        }
        else if (route.reachable)
        {
            drawPathPass(route.path, 0, outboundEnd, RGB(255, 255, 255), 8, false);
            drawPathPass(route.path, 0, outboundEnd, RGB(210, 45, 45), 3, false);

            if (hasDepotReturn)
            {
                drawPathPass(route.path, outboundEnd, route.path.size(), RGB(255, 255, 255), 6,
                             false);
                drawPathPass(route.path, outboundEnd, route.path.size(), RGB(45, 105, 180), 1,
                             true);
            }
        }

        for (int i = 0; i < g_graph->getNodeCount(); ++i)
        {
            const Node* node = g_graph->getNodeAt(i);
            drawNodeIcon(buffer, view.map(node->x, node->y), node->type, node->id);
        }

        if (vehicleState.active)
        {
            const Node* vehicleNode = g_graph->getNodeById(vehicleState.currentNodeId);
            if (vehicleNode)
                drawVehicleMarker(buffer, view.map(vehicleNode->x, vehicleNode->y));
        }

        const bool showRouteWeights = route.visitOrder.empty() || g_canvasView.zoom >= 1.3;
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

        std::vector<size_t> servicePathIndices(route.visitOrder.size(), route.path.size());
        size_t searchStart = 0;

        for (size_t i = 0; i < route.visitOrder.size(); ++i)
        {
            for (size_t pathIndex = searchStart + 1; pathIndex < route.path.size(); ++pathIndex)
            {
                if (route.path[pathIndex] == route.visitOrder[i])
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
            if (pathIndex == 0 || pathIndex >= route.path.size())
                continue;

            const Node* from = g_graph->getNodeById(route.path[pathIndex - 1]);
            const Node* to = g_graph->getNodeById(route.path[pathIndex]);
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
            drawVisitBadge(buffer, badgeCenter, static_cast<int>(i) + 1);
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
        if (route.reachable)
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
        SetTextColor(buffer, RGB(80, 40, 45));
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

        int legendX = 24;
        const char* legend[] = {"Warehouse", "Delivery", "Transfer", "Traveled route",
                                "Jam", "Planned route"};
        const COLORREF colors[] = {RGB(34, 85, 150), RGB(45, 155, 100), RGB(108, 119, 132),
                                   RGB(210, 45, 45), RGB(230, 148, 76), RGB(45, 105, 180)};
        for (int i = 0; i < 6; ++i)
        {
            if (i < 3)
            {
                const NodeType type =
                    i == 0 ? WAREHOUSE : (i == 1 ? DELIVERY_POINT : TRANSFER_STATION);
                drawNodeIcon(buffer, {legendX + 9, 120}, type);
            }
            else if (i == 5)
            {
                HPEN returnPen = CreatePen(PS_SOLID, 2, colors[i]);
                HGDIOBJ previousPen = SelectObject(buffer, returnPen);
                for (int dash = 0; dash < 3; ++dash)
                {
                    const int dashX = legendX + dash * 8;
                    MoveToEx(buffer, dashX, 120, nullptr);
                    LineTo(buffer, dashX + 5, 120);
                }
                SelectObject(buffer, previousPen);
                DeleteObject(returnPen);
            }
            else
            {
                HBRUSH brush = CreateSolidBrush(colors[i]);
                RECT swatch = {legendX, 114, legendX + 13, 127};
                FillRect(buffer, &swatch, brush);
                DeleteObject(brush);
            }

            SetTextColor(buffer, RGB(70, 78, 88));
            const int labelWidth = static_cast<int>(strlen(legend[i]));
            TextOutA(buffer, legendX + 30, 111, legend[i], labelWidth);

            SIZE textSize = {};
            GetTextExtentPoint32A(buffer, legend[i], labelWidth, &textSize);
            legendX += std::max(60, static_cast<int>(textSize.cx) + 40);
        }

        drawVisitBadge(buffer, {legendX + 10, 120}, 1);
        SetTextColor(buffer, RGB(70, 78, 88));
        TextOutA(buffer, legendX + 30, 111, "Stop order", 10);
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
        case ID_ADD_NODE:
        {
            if (!parseIntField(hwnd, 0, a) || getText(GetDlgItem(hwnd, ID_FIELD_B)).empty() ||
                getText(GetDlgItem(hwnd, ID_FIELD_C)).empty() || !parseDoubleField(hwnd, 3, d) || !parseDoubleField(hwnd, 4, e))
            {
                MessageBoxA(hwnd, "For Add Node, enter: ID, Name, Type, X, Y.", "Input validation",
                            MB_OK | MB_ICONWARNING);
                return;
            }

            std::string typeText = getText(GetDlgItem(hwnd, ID_FIELD_C));
            NodeType type;
            if (typeText == "WAREHOUSE")
                type = WAREHOUSE;
            else if (typeText == "DELIVERY_POINT")
                type = DELIVERY_POINT;
            else if (typeText == "TRANSFER_STATION")
                type = TRANSFER_STATION;
            else
            {
                MessageBoxA(hwnd, "Type must be WAREHOUSE, DELIVERY_POINT, or TRANSFER_STATION.",
                            "Input validation", MB_OK | MB_ICONWARNING);
                return;
            }

            const bool nodeExistedBefore = g_graph->getNodeById(a) != nullptr;
            const bool executionWasActive = g_graph->getVehicleExecutionState().active;
            output = captureOutput([&] {
                g_graph->addNode(a, getText(GetDlgItem(hwnd, ID_FIELD_B)), type, d, e);
            });
            if (output.empty())
                output = "Node added. (No error was reported.)";
            const bool nodeExistsAfter = g_graph->getNodeById(a) != nullptr;
            clearGuiPlanContext(output, !nodeExistedBefore && nodeExistsAfter, executionWasActive);
            showResult(output);
            break;
        }

        case ID_DELETE_NODE:
        {
            if (!parseIntField(hwnd, 0, a))
            {
                MessageBoxA(hwnd, "Enter a valid node ID in field A.", "Input validation",
                            MB_OK | MB_ICONWARNING);
                return;
            }
            const bool nodeExistedBefore = g_graph->getNodeById(a) != nullptr;
            const bool executionWasActive = g_graph->getVehicleExecutionState().active;
            output = captureOutput([&] { g_graph->deleteNode(a); });
            const bool nodeExistsAfter = g_graph->getNodeById(a) != nullptr;
            clearGuiPlanContext(output, nodeExistedBefore && !nodeExistsAfter, executionWasActive);
            showResult(output);
            break;
        }

        case ID_ADD_EDGE:
        {
            if (!parseIntField(hwnd, 0, a) || !parseIntField(hwnd, 1, b) || !parseDoubleField(hwnd, 2, c) ||
                !parseDoubleField(hwnd, 3, d) || !parseDoubleField(hwnd, 4, e) || c < 0 || d < 0 ||
                e < 0 || a == b)
            {
                MessageBoxA(hwnd,
                            "For Add Road, enter From, To, Time, Distance, Cost. From and To must "
                            "be different, and weights must be non-negative.",
                            "Input validation", MB_OK | MB_ICONWARNING);
                return;
            }
            const bool roadExistedBefore = g_graph->findEdge(a, b) != nullptr;
            const bool executionWasActive = g_graph->getVehicleExecutionState().active;
            output = captureOutput([&] { g_graph->addEdge(a, b, c, d, e); });
            if (output.empty())
                output = "Road added. (No error was reported.)";
            const bool roadExistsAfter = g_graph->findEdge(a, b) != nullptr;
            if (!roadExistedBefore && roadExistsAfter)
            {
                g_highlightedRoadFrom = a;
                g_highlightedRoadTo = b;
                output += "\nNew road is highlighted in blue until the next operation.";
            }
            clearGuiPlanContext(output, !roadExistedBefore && roadExistsAfter,
                                executionWasActive);
            showResult(output);
            break;
        }

        case ID_DELETE_EDGE:
        {
            if (!parseIntField(hwnd, 0, a) || !parseIntField(hwnd, 1, b))
            {
                MessageBoxA(hwnd, "For Delete Road, enter From and To in fields A and B.",
                            "Input validation", MB_OK | MB_ICONWARNING);
                return;
            }
            const bool roadExistedBefore = g_graph->findEdge(a, b) != nullptr;
            const bool executionWasActive = g_graph->getVehicleExecutionState().active;
            output = captureOutput([&] { g_graph->deleteEdge(a, b); });
            const bool roadExistsAfter = g_graph->findEdge(a, b) != nullptr;
            clearGuiPlanContext(output, roadExistedBefore && !roadExistsAfter, executionWasActive);
            showResult(output);
            break;
        }

        case ID_SHORTEST:
        case ID_LOWEST_COST:
        case ID_FASTEST:
            if (!parseIntField(hwnd, 0, a) || !parseIntField(hwnd, 1, b))
            {
                MessageBoxA(hwnd, "Enter start node ID in field A and end node ID in field B.",
                            "Input validation", MB_OK | MB_ICONWARNING);
                return;
            }
            if (!GuiState::canRunPointToPointQuery(
                    g_graph->getVehicleExecutionState().active))
            {
                showResult("Point-to-point queries are unavailable while a full delivery is "
                           "being executed. Finish or reset the current delivery first.");
                break;
            }
            output = captureOutput([&] { g_graph->dijkstra(a, b, strategyForCommand(command)); });
            g_lastStartId = a;
            g_lastEndId = b;
            g_lastStrategy = strategyForCommand(command);
            g_lastPlanMode = g_graph->getLastDeliveryRoute().reachable
                                 ? LastPlanMode::DIRECT
                                 : LastPlanMode::NONE;
            showResult(output);
            break;

        case ID_FULL_DISTANCE:
        case ID_FULL_COST:
        case ID_FULL_FASTEST:
            if (!parseIntField(hwnd, 0, a))
            {
                MessageBoxA(hwnd, "Enter the warehouse ID in field A.",
                            "Input validation", MB_OK | MB_ICONWARNING);
                return;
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
            showResult(output);
            break;

        case ID_INSERT_URGENT:
            if (!GuiState::canInsertUrgentOrder(
                    g_lastPlanMode, g_graph->getVehicleExecutionState().active,
                    g_lastWarehouseId))
            {
                MessageBoxA(hwnd, "An active full delivery route is required before inserting an urgent order.",
                            "Urgent order", MB_OK | MB_ICONWARNING);
                return;
            }

            if (!parseIntField(hwnd, 0, a) || !parseIntField(hwnd, 1, b) ||
                !parseDoubleField(hwnd, 2, c) || !parseDoubleField(hwnd, 3, d) ||
                !parseDoubleField(hwnd, 4, e))
            {
                MessageBoxA(hwnd, "Urgent order fields: A order ID, B destination, C quantity, D earliest time, E latest time.",
                            "Input validation", MB_OK | MB_ICONWARNING);
                return;
            }

            {
                bool inserted = false;
                output = captureOutput([&] {
                    inserted = g_graph->insertUrgentOrderAndReplan(
                        a, b, c, d, e, g_lastWarehouseId, g_lastStrategy);
                });
                showResult(output);
                if (inserted)
                {
                    g_lastPlanMode = LastPlanMode::FULL;
                }
            }
            break;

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
            g_lastPlanMode = GuiState::planModeAfterAdvance(
                g_graph->getVehicleExecutionState().active,
                g_graph->getLastDeliveryRoute());
            showResult(output);
            break;

        case ID_RESET_VEHICLE_STATE:
            output = captureOutput([&] { g_graph->resetDeliveryExecution(); });
            g_lastPlanMode = LastPlanMode::NONE;
            showResult(output + "\n" + g_graph->getVehicleExecutionSummary());
            break;

        case ID_SIMULATE_TRAFFIC:
            simulateTrafficAndRefresh(false);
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
            showResult(output);
            break;

        case ID_SHOW_NODES:
            output = captureOutput([&] { g_graph->displayNodes(); });
            showResult(output);
            break;

        }
        InvalidateRect(g_canvas, nullptr, TRUE);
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
    case WM_COMMAND:
        if (HIWORD(wParam) == BN_CLICKED)
        {
            const int command = LOWORD(wParam);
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
            RECT client = {};
            GetClientRect(hwnd, &client);
            const int canvasWidth = std::max(320, static_cast<int>(client.right) - 475);
            const int canvasHeight = std::max(320, static_cast<int>(client.bottom) - 40);
            const int resultHeight = std::max(48, static_cast<int>(client.bottom) - 766);
            MoveWindow(g_canvas, 455, 20, canvasWidth, canvasHeight, TRUE);
            MoveWindow(g_result, 20, 746, 405, resultHeight, TRUE);
            InvalidateRect(g_canvas, nullptr, FALSE);
        }
        return 0;

    case WM_TIMER:
        if (wParam == ID_TRAFFIC_TIMER)
        {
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

    HWND hwnd = CreateWindowExA(0, CLASS_NAME, "E-Commerce Logistics Path Planning",
                                WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                                CW_USEDEFAULT, CW_USEDEFAULT, 1400, 900, nullptr, nullptr, instance,
                                nullptr);
    if (!hwnd)
        return 1;

    createLabel(hwnd, instance, "Full delivery: field A is the warehouse ID.", 20, 4, 420);
    createLabel(hwnd, instance, "Urgent order: A ID, B destination, C quantity, D/E time window.", 20, 27, 420);

    const char* labels[] = {"A: ID / From / Warehouse", "B: Name / To / End", "C: Type / Time",
                            "D: X / Distance", "E: Y / Cost"};

    for (int i = 0; i < 5; ++i)
    {
        int y = 58 + i * 39;
        createLabel(hwnd, instance, labels[i], 20, y + 3, 190);
        createInput(hwnd, instance, ID_FIELD_A + i, 215, y, 210, i == 0 ? "1" : "");
    }


    createLabel(hwnd, instance, "Node management", 20, 250, 180);
    createButton(hwnd, instance, "Add Node", ID_ADD_NODE, 20, 278, 195);
    createButton(hwnd, instance, "Delete Node", ID_DELETE_NODE, 230, 278, 195);

    createLabel(hwnd, instance, "Road management", 20, 320, 180);
    createButton(hwnd, instance, "Add Road", ID_ADD_EDGE, 20, 348, 195);
    createButton(hwnd, instance, "Delete Road", ID_DELETE_EDGE, 230, 348, 195);

    createLabel(hwnd, instance, "Path planning", 20, 390, 180);
    createButton(hwnd, instance, "Distance", ID_SHORTEST, 20, 418, 125);
    createButton(hwnd, instance, "Lowest Cost", ID_LOWEST_COST, 160, 418, 125);
    createButton(hwnd, instance, "Fastest Time", ID_FASTEST, 300, 418, 125);

    createLabel(hwnd, instance, "Full delivery planning", 20, 460, 240);
    createButton(hwnd, instance, "Full (Distance)", ID_FULL_DISTANCE, 20, 488, 125);
    createButton(hwnd, instance, "Full (Cost)", ID_FULL_COST, 160, 488, 125);
    createButton(hwnd, instance, "Full (Fastest)", ID_FULL_FASTEST, 300, 488, 125);

    createLabel(hwnd, instance, "Network and live traffic (auto every 30s)", 20, 530, 405);
    createButton(hwnd, instance, "Show Adjacency Matrix", ID_MATRIX, 20, 558, 195);
    createButton(hwnd, instance, "Show Adjacency List", ID_SHOW_NODES, 230, 558, 195);
    createButton(hwnd, instance, "Simulate Traffic", ID_SIMULATE_TRAFFIC, 20, 598, 195);
    createButton(hwnd, instance, "Insert Urgent Order", ID_INSERT_URGENT, 230, 598, 195);

    createButton(hwnd, instance, "Zoom In", ID_ZOOM_IN, 20, 638, 125);
    createButton(hwnd, instance, "Zoom Out", ID_ZOOM_OUT, 160, 638, 125);
    createButton(hwnd, instance, "Reset View", ID_RESET_VIEW, 300, 638, 125);

    createButton(hwnd, instance, "Advance Delivery", ID_ADVANCE_DELIVERY, 20, 678, 195);
    createButton(hwnd, instance, "Reset Vehicle State", ID_RESET_VEHICLE_STATE, 230, 678, 195);

    createLabel(hwnd, instance, "Operation result", 20, 718, 180);
    createButton(hwnd, instance, "Clear Output", ID_CLEAR_OUTPUT, 230, 713, 195);
    g_result = CreateWindowExA(
        WS_EX_CLIENTEDGE, "EDIT", loadMessage.c_str(),
        WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY | WS_VSCROLL, 20, 746,
        405, 100, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_RESULT)), instance,
        nullptr);

    g_canvas = CreateWindowExA(
        WS_EX_CLIENTEDGE, CANVAS_CLASS_NAME, "", WS_CHILD | WS_VISIBLE, 455, 20, 920, 820, hwnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_GRAPH_CANVAS)), instance, nullptr);

    if (!g_result || !g_canvas)
        return 1;

    SetTimer(hwnd, ID_TRAFFIC_TIMER, TRAFFIC_INTERVAL_MS, nullptr);

    ShowWindow(hwnd, showCommand);
    UpdateWindow(hwnd);

    MSG msg = {};
    while (GetMessageA(&msg, nullptr, 0, 0) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return static_cast<int>(msg.wParam);
}
