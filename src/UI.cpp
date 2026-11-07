#include <windows.h>
#include "Graph.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>

namespace
{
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

const char CLASS_NAME[] = "LogisticsSystemWindow";
HWND g_result = nullptr;
HWND g_fields[5] = {};
std::unique_ptr<Graph> g_graph;

std::string getText(HWND control)
{
    int length = GetWindowTextLengthA(control);
    std::string value(static_cast<size_t>(length) + 1, '\0');
    GetWindowTextA(control, value.data(), length + 1);
    value.resize(static_cast<size_t>(length));
    return value;
}

bool parseIntField(int index, int& value)
{
    const std::string text = getText(g_fields[index]);
    if (text.empty())
        return false;

    char* end = nullptr;
    long parsed = std::strtol(text.c_str(), &end, 10);
    if (end == text.c_str() || *end != '\0' || parsed < -2147483647L - 1 || parsed > 2147483647L)
        return false;

    value = static_cast<int>(parsed);
    return true;
}

bool parseDoubleField(int index, double& value)
{
    const std::string text = getText(g_fields[index]);
    if (text.empty())
        return false;

    char* end = nullptr;
    double parsed = std::strtod(text.c_str(), &end);
    if (end == text.c_str() || *end != '\0' || !std::isfinite(parsed))
        return false;

    value = parsed;
    return true;
}

void showResult(const std::string& text)
{
    SetWindowTextA(g_result, text.c_str());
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

void createLabel(HWND parent, HINSTANCE instance, const char* text, int x, int y, int width = 125)
{
    CreateWindowA("STATIC", text, WS_CHILD | WS_VISIBLE, x, y, width, 24, parent, nullptr, instance,
                  nullptr);
}

HWND createInput(HWND parent, HINSTANCE instance, int id, int x, int y, int width = 190)
{
    return CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, x,
                           y, width, 25, parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                           instance, nullptr);
}

void createButton(HWND parent, HINSTANCE instance, const char* text, int id, int x, int y,
                  int width = 170)
{
    CreateWindowA("BUTTON", text, WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, x, y, width, 34, parent,
                  reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance, nullptr);
}

void handleCommand(HWND hwnd, int command)
{
    if (!g_graph)
        return;

    try
    {
        std::string output;
        int a = 0, b = 0;
        double c = 0, d = 0, e = 0;

        switch (command)
        {
        case ID_ADD_NODE:
        {
            if (!parseIntField(0, a) || getText(g_fields[1]).empty() ||
                getText(g_fields[2]).empty() || !parseDoubleField(3, d) || !parseDoubleField(4, e))
            {
                MessageBoxA(hwnd, "For Add Node, enter: ID, Name, Type, X, Y.", "Input validation",
                            MB_OK | MB_ICONWARNING);
                return;
            }

            std::string typeText = getText(g_fields[2]);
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

            output = captureOutput([&] { g_graph->addNode(a, getText(g_fields[1]), type, d, e); });
            if (output.empty())
                output = "Node added. (No error was reported.)";
            showResult(output);
            break;
        }

        case ID_DELETE_NODE:
            if (!parseIntField(0, a))
            {
                MessageBoxA(hwnd, "Enter a valid node ID in field A.", "Input validation",
                            MB_OK | MB_ICONWARNING);
                return;
            }
            output = captureOutput([&] { g_graph->deleteNode(a); });
            showResult(output);
            break;

        case ID_ADD_EDGE:
            if (!parseIntField(0, a) || !parseIntField(1, b) || !parseDoubleField(2, c) ||
                !parseDoubleField(3, d) || !parseDoubleField(4, e) || c < 0 || d < 0 || e < 0)
            {
                MessageBoxA(hwnd,
                            "For Add Road, enter From, To, Time, Distance, Cost. Weights must be "
                            "non-negative.",
                            "Input validation", MB_OK | MB_ICONWARNING);
                return;
            }
            output = captureOutput([&] { g_graph->addEdge(a, b, c, d, e); });
            if (output.empty())
                output = "Road added. (No error was reported.)";
            showResult(output);
            break;

        case ID_DELETE_EDGE:
            if (!parseIntField(0, a) || !parseIntField(1, b))
            {
                MessageBoxA(hwnd, "For Delete Road, enter From and To in fields A and B.",
                            "Input validation", MB_OK | MB_ICONWARNING);
                return;
            }
            output = captureOutput([&] { g_graph->deleteEdge(a, b); });
            showResult(output);
            break;

        case ID_SHORTEST:
        case ID_LOWEST_COST:
            if (!parseIntField(0, a) || !parseIntField(1, b))
            {
                MessageBoxA(hwnd, "Enter start node ID in field A and end node ID in field B.",
                            "Input validation", MB_OK | MB_ICONWARNING);
                return;
            }
            output =
                captureOutput([&] { g_graph->dijkstra(a, b, command == ID_SHORTEST ? 1 : 2); });
            showResult(output);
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
            handleCommand(hwnd, LOWORD(wParam));
            return 0;
        }
        break;

    case WM_DESTROY:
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

    HWND hwnd = CreateWindowExA(0, CLASS_NAME, "E-Commerce Logistics Path Planning",
                                WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 920, 760,
                                nullptr, nullptr, instance, nullptr);

    if (!hwnd)
        return 1;

    createLabel(hwnd, instance,
                "Fields are reused by each operation. For node type use WAREHOUSE / DELIVERY_POINT "
                "/ TRANSFER_STATION.",
                25, 18, 850);

    const char* labels[] = {"A: ID / From / Start", "B: Name / To / End", "C: Type / Time",
                            "D: X / Distance", "E: Y / Cost"};

    for (int i = 0; i < 5; ++i)
    {
        int y = 58 + i * 39;
        createLabel(hwnd, instance, labels[i], 25, y + 3, 155);
        g_fields[i] = createInput(hwnd, instance, ID_FIELD_A + i, 190, y, 250);
    }

    createLabel(hwnd, instance, "Node management", 485, 58, 180);
    createButton(hwnd, instance, "Add Node", ID_ADD_NODE, 485, 86, 175);
    createButton(hwnd, instance, "Delete Node", ID_DELETE_NODE, 675, 86, 175);

    createLabel(hwnd, instance, "Road management", 485, 138, 180);
    createButton(hwnd, instance, "Add Road", ID_ADD_EDGE, 485, 166, 175);
    createButton(hwnd, instance, "Delete Road", ID_DELETE_EDGE, 675, 166, 175);

    createLabel(hwnd, instance, "Path planning", 485, 218, 180);
    createButton(hwnd, instance, "Shortest Distance", ID_SHORTEST, 485, 246, 175);
    createButton(hwnd, instance, "Lowest Cost", ID_LOWEST_COST, 675, 246, 175);

    createLabel(hwnd, instance, "Network information", 25, 270, 200);
    createButton(hwnd, instance, "Show Adjacency Matrix", ID_MATRIX, 25, 300, 205);
    createButton(hwnd, instance, "Show Adjacency List", ID_SHOW_NODES, 245, 300, 205);

    createLabel(hwnd, instance, "Operation result", 25, 350, 180);
    g_result = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", loadMessage.c_str(),
                               WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL |
                                   ES_AUTOHSCROLL | ES_READONLY | WS_VSCROLL | WS_HSCROLL,
                               25, 380, 850, 300, hwnd,
                               reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_RESULT)), instance,
                               nullptr);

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
