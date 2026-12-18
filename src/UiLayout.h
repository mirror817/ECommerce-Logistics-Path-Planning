#ifndef UI_LAYOUT_H
#define UI_LAYOUT_H

namespace UiLayout
{
enum class Module
{
    OVERVIEW,
    NETWORK,
    ROUTING,
    ORDERS,
    DISPATCH,
    TRAFFIC
};

enum class InspectorPage
{
    CONTEXT
};

enum class NetworkPage
{
    NODES,
    ROADS,
    DIAGNOSTICS
};

enum class NodeView
{
    LIST,
    ADD
};

enum class RoadView
{
    LIST,
    ADD
};

enum class OrderView
{
    LIST,
    ADD_URGENT
};

enum class DispatchView
{
    PLAN,
    EXECUTE,
    HISTORY
};

struct Rect
{
    int x;
    int y;
    int width;
    int height;
};

struct ShellState
{
    Module activeModule = Module::OVERVIEW;
    InspectorPage inspectorPage = InspectorPage::CONTEXT;
    NetworkPage networkPage = NetworkPage::NODES;
    NodeView nodeView = NodeView::LIST;
    RoadView roadView = RoadView::LIST;
    OrderView orderView = OrderView::LIST;
    DispatchView dispatchView = DispatchView::PLAN;
    int selectedNodeId = 0;
    int selectedRoadFrom = 0;
    int selectedRoadTo = 0;
    int selectedOrderId = 0;
    int selectedDispatchStopIndex = 0;
    int selectedTrafficRoadFrom = 0;
    int selectedTrafficRoadTo = 0;
    bool logExpanded = true;
};

struct LayoutRects
{
    Rect topBar;
    Rect navigation;
    Rect workspace;
    Rect canvasToolbar;
    Rect canvas;
    Rect inspector;
    Rect logPanel;
    Rect logHeader;
    Rect logContent;
    Rect statusBar;
};

inline const char* moduleTitle(Module module)
{
    switch (module)
    {
    case Module::OVERVIEW:
        return "Overview";
    case Module::NETWORK:
        return "Network";
    case Module::ROUTING:
        return "Routing";
    case Module::ORDERS:
        return "Orders";
    case Module::DISPATCH:
        return "Dispatch";
    case Module::TRAFFIC:
        return "Traffic";
    }

    return "Overview";
}

inline LayoutRects calculateLayout(int clientWidth, int clientHeight, bool logExpanded)
{
    constexpr int topBarHeight = 52;
    constexpr int navigationWidth = 176;
    constexpr int inspectorWidth = 340;
    constexpr int statusBarHeight = 28;
    constexpr int gap = 8;
    constexpr int canvasToolbarHeight = 36;
    constexpr int collapsedLogHeight = 30;
    constexpr int expandedLogHeight = 110;

    const int safeWidth = clientWidth > 0 ? clientWidth : 1;
    const int safeHeight = clientHeight > 0 ? clientHeight : 1;
    const int contentTop = topBarHeight;
    const int contentBottom = safeHeight - statusBarHeight;
    const int contentHeight = contentBottom > contentTop ? contentBottom - contentTop : 1;
    const int workspaceX = navigationWidth + gap;
    const int inspectorX = safeWidth - inspectorWidth;
    const int workspaceWidth = inspectorX - workspaceX - gap > 1 ? inspectorX - workspaceX - gap : 1;
    const int logHeight = logExpanded ? expandedLogHeight : collapsedLogHeight;
    const int logY = contentBottom - logHeight;
    const int canvasTop = contentTop + canvasToolbarHeight;
    const int canvasHeight = logY - canvasTop - gap > 1 ? logY - canvasTop - gap : 1;

    LayoutRects layout;
    layout.topBar = {0, 0, safeWidth, topBarHeight};
    layout.navigation = {0, contentTop, navigationWidth, contentHeight};
    layout.workspace = {workspaceX, contentTop, workspaceWidth, contentHeight};
    layout.canvasToolbar = {workspaceX, contentTop, workspaceWidth, canvasToolbarHeight};
    layout.canvas = {workspaceX, canvasTop, workspaceWidth, canvasHeight};
    layout.inspector = {inspectorX, contentTop, inspectorWidth, contentHeight};
    layout.logPanel = {workspaceX, logY, workspaceWidth, logHeight};
    layout.logHeader = {workspaceX, logY, workspaceWidth, collapsedLogHeight};
    layout.logContent = {workspaceX, logY + collapsedLogHeight, workspaceWidth,
                         logHeight > collapsedLogHeight ? logHeight - collapsedLogHeight : 0};
    layout.statusBar = {0, contentBottom, safeWidth, statusBarHeight};
    return layout;
}
} // namespace UiLayout

#endif
