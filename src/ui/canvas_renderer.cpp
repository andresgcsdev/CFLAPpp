#include "cflap/ui/canvas_renderer.h"

#include "cflap/ui/theme_colors.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace cflap::ui {
namespace {

int scaled(int value, double zoom) {
    return static_cast<int>(std::lround(value * zoom));
}

struct RenderResources {
    explicit RenderResources(double zoom)
        : stateBrush(CreateSolidBrush(colors::stateFill)),
          selectedStateBrush(CreateSolidBrush(colors::stateSelected)),
          transitionPen(CreatePen(PS_SOLID, std::max(1, scaled(2, zoom)),
                                 colors::transition)),
          selectedTransitionPen(CreatePen(PS_SOLID, std::max(1, scaled(2, zoom)),
                                          colors::accent)),
          statePen(CreatePen(PS_SOLID, std::max(1, scaled(2, zoom)),
                             colors::transition)),
          selectedStatePen(CreatePen(PS_SOLID, std::max(1, scaled(3, zoom)),
                                     colors::accent)),
          arrowPen(CreatePen(PS_SOLID, std::max(1, scaled(1, zoom)),
                             colors::transition)),
          selectedArrowPen(CreatePen(PS_SOLID, std::max(1, scaled(1, zoom)),
                                     colors::accent)),
          transitionArrowBrush(CreateSolidBrush(colors::transition)),
          selectedArrowBrush(CreateSolidBrush(colors::accent)),
          previewPen(CreatePen(PS_DASH, std::max(1, scaled(2, zoom)),
                               colors::accent)) {}

    ~RenderResources() {
        for (HGDIOBJ object : {static_cast<HGDIOBJ>(stateBrush),
                               static_cast<HGDIOBJ>(selectedStateBrush),
                               static_cast<HGDIOBJ>(transitionPen),
                               static_cast<HGDIOBJ>(selectedTransitionPen),
                               static_cast<HGDIOBJ>(statePen),
                               static_cast<HGDIOBJ>(selectedStatePen),
                               static_cast<HGDIOBJ>(arrowPen),
                               static_cast<HGDIOBJ>(selectedArrowPen),
                               static_cast<HGDIOBJ>(transitionArrowBrush),
                               static_cast<HGDIOBJ>(selectedArrowBrush),
                               static_cast<HGDIOBJ>(previewPen)}) {
            if (object != nullptr) {
                DeleteObject(object);
            }
        }
    }

    HBRUSH stateBrush;
    HBRUSH selectedStateBrush;
    HPEN transitionPen;
    HPEN selectedTransitionPen;
    HPEN statePen;
    HPEN selectedStatePen;
    HPEN arrowPen;
    HPEN selectedArrowPen;
    HBRUSH transitionArrowBrush;
    HBRUSH selectedArrowBrush;
    HPEN previewPen;
};

POINT worldToCanvas(int x, int y, int scrollX, int scrollY, double zoom) {
    return {
        static_cast<LONG>(std::lround((x - scrollX) * zoom)),
        static_cast<LONG>(std::lround(
            kToolbarHeight + (y - kToolbarHeight - scrollY) * zoom))};
}

bool intersectsViewport(double minX, double minY, double maxX, double maxY,
                               double viewLeft, double viewTop, double viewRight,
                               double viewBottom) {
            return maxX >= viewLeft && minX <= viewRight && maxY >= viewTop &&
                   minY <= viewBottom;
}

bool stateIntersectsViewport(const LbaState& state, bool isStart,
                                     double viewLeft, double viewTop,
                                     double viewRight, double viewBottom) {
            const double horizontalMargin = isStart ? 58.0 : kStateRadius;
            return intersectsViewport(
                state.x - horizontalMargin, state.y - kStateRadius,
                state.x + kStateRadius, state.y + kStateRadius,
                viewLeft, viewTop, viewRight, viewBottom);
}

bool transitionIntersectsViewport(const LbaAutomaton& automaton,
                                          const LbaTransition& transition,
                                          double viewLeft, double viewTop,
                                          double viewRight, double viewBottom) {
            if (transition.from < 0 || transition.to < 0 ||
                static_cast<std::size_t>(transition.from) >= automaton.states.size() ||
                static_cast<std::size_t>(transition.to) >= automaton.states.size()) {
                return false;
            }

            const auto& from =
                automaton.states[static_cast<std::size_t>(transition.from)];
            const auto& to = automaton.states[static_cast<std::size_t>(transition.to)];
            const double marginX = transition.from == transition.to ? 70.0 : 60.0;
            const double marginY = transition.from == transition.to ? 80.0 : 30.0;
            return intersectsViewport(
                std::min(from.x, to.x) - marginX, std::min(from.y, to.y) - marginY,
                std::max(from.x, to.x) + marginX, std::max(from.y, to.y) + marginY,
                viewLeft, viewTop, viewRight, viewBottom);
}

void drawArrowHead(HDC dc, POINT tip, double dx, double dy, HBRUSH brush,
                   HPEN pen, double zoom) {
    const double length = std::sqrt(dx * dx + dy * dy);
    if (length == 0.0) {
        return;
    }
    dx /= length;
    dy /= length;
    const double wing = 10.0 * zoom;
    POINT points[3] = {
        tip,
        {static_cast<LONG>(tip.x - wing * dx - wing * 0.55 * dy),
         static_cast<LONG>(tip.y - wing * dy + wing * 0.55 * dx)},
        {static_cast<LONG>(tip.x - wing * dx + wing * 0.55 * dy),
         static_cast<LONG>(tip.y - wing * dy - wing * 0.55 * dx)},
    };
    HGDIOBJ oldBrush = SelectObject(dc, brush);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    Polygon(dc, points, 3);
    SelectObject(dc, oldBrush);
    SelectObject(dc, oldPen);
}

void drawTransition(HDC dc, const LbaAutomaton& automaton,
                    const LbaTransition& transition, bool selected,
                    int scrollX, int scrollY, double zoom,
                    const RenderResources& resources) {
    const auto& from = automaton.states[static_cast<std::size_t>(transition.from)];
    const auto& to = automaton.states[static_cast<std::size_t>(transition.to)];
    const POINT fromPoint =
        worldToCanvas(from.x, from.y, scrollX, scrollY, zoom);
    const POINT toPoint = worldToCanvas(to.x, to.y, scrollX, scrollY, zoom);
    const int fromX = fromPoint.x;
    const int fromY = fromPoint.y;
    const int toX = toPoint.x;
    const int toY = toPoint.y;
    const int radius = std::max(4, scaled(kStateRadius, zoom));
    HPEN pen = selected ? resources.selectedTransitionPen
                        : resources.transitionPen;
    HBRUSH arrowBrush = selected ? resources.selectedArrowBrush
                                 : resources.transitionArrowBrush;
    HPEN arrowPen = selected ? resources.selectedArrowPen : resources.arrowPen;
    HGDIOBJ oldPen = SelectObject(dc, pen);

    if (transition.from == transition.to) {
        POINT loop[4] = {
            {fromX - scaled(12, zoom), fromY - radius + scaled(2, zoom)},
            {fromX - scaled(34, zoom), fromY - scaled(72, zoom)},
            {fromX + scaled(34, zoom), fromY - scaled(72, zoom)},
            {fromX + scaled(12, zoom), fromY - radius + scaled(2, zoom)},
        };
        PolyBezier(dc, loop, 4);
        drawArrowHead(dc, loop[3], 1, 2, arrowBrush, arrowPen, zoom);
        RECT labelRect{fromX - scaled(68, zoom), fromY - scaled(75, zoom),
                       fromX + scaled(68, zoom), fromY - scaled(52, zoom)};
        const std::string label = std::string(1, transition.read) + "/" +
                                  transition.write + "," + transition.move;
        DrawTextA(dc, label.c_str(), -1, &labelRect,
                  DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    } else {
        const double dx = static_cast<double>(toX - fromX);
        const double dy = static_cast<double>(toY - fromY);
        const double distance = std::max(1.0, std::sqrt(dx * dx + dy * dy));
        const POINT start{
            static_cast<LONG>(fromX + dx * radius / distance),
            static_cast<LONG>(fromY + dy * radius / distance)};
        const POINT end{
            static_cast<LONG>(toX - dx * (radius + scaled(3, zoom)) / distance),
            static_cast<LONG>(toY - dy * (radius + scaled(3, zoom)) / distance)};
        MoveToEx(dc, start.x, start.y, nullptr);
        LineTo(dc, end.x, end.y);
        drawArrowHead(dc, end, dx, dy, arrowBrush, arrowPen, zoom);

        const int midX = (start.x + end.x) / 2;
        const int midY = (start.y + end.y) / 2;
        RECT labelRect{midX - scaled(60, zoom), midY - scaled(24, zoom),
                       midX + scaled(60, zoom), midY - scaled(4, zoom)};
        const std::string label = std::string(1, transition.read) + "/" +
                                  transition.write + "," + transition.move;
        DrawTextA(dc, label.c_str(), -1, &labelRect,
                  DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    SelectObject(dc, oldPen);
}

void drawState(HDC dc, const LbaAutomaton& automaton, std::size_t index,
               int selectedState, int scrollX, int scrollY, double zoom,
               const RenderResources& resources) {
    const auto& state = automaton.states[index];
    const POINT position =
        worldToCanvas(state.x, state.y, scrollX, scrollY, zoom);
    const int x = position.x;
    const int y = position.y;
    const int radius = std::max(4, scaled(kStateRadius, zoom));
    const bool selected = static_cast<int>(index) == selectedState;
    HBRUSH brush =
        selected ? resources.selectedStateBrush : resources.stateBrush;
    HPEN pen = selected ? resources.selectedStatePen : resources.statePen;
    HBRUSH arrowBrush = selected ? resources.selectedArrowBrush
                                 : resources.transitionArrowBrush;
    HPEN arrowPen = selected ? resources.selectedArrowPen : resources.arrowPen;
    HGDIOBJ oldBrush = SelectObject(dc, brush);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    Ellipse(dc, x - radius, y - radius, x + radius, y + radius);
    if (state.accepting) {
        const int inset = std::max(2, scaled(5, zoom));
        Ellipse(dc, x - radius + inset, y - radius + inset,
                x + radius - inset, y + radius - inset);
    }

    if (automaton.startState == static_cast<int>(index)) {
        MoveToEx(dc, x - scaled(58, zoom), y, nullptr);
        LineTo(dc, x - radius - 1, y);
        drawArrowHead(dc, {x - radius, y}, 1, 0, arrowBrush, arrowPen, zoom);
    }

    SetBkMode(dc, TRANSPARENT);
    RECT textRect{x - radius + scaled(3, zoom), y - scaled(12, zoom),
                  x + radius - scaled(3, zoom), y + scaled(12, zoom)};
    DrawTextA(dc, state.name.c_str(), -1, &textRect,
              DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

    SelectObject(dc, oldBrush);
    SelectObject(dc, oldPen);
}

} // namespace

void paintDiagram(HDC dc, const RECT& client, const LbaAutomaton& automaton,
                  int selectedState, int selectedTransition, bool placingState,
                  bool addingTransition, int transitionFrom,
                  POINT transitionCursor, bool sidebarVisible,
                  int scrollX, int scrollY, double zoom) {
    const int sidebarLeft =
        static_cast<int>(client.right) - (sidebarVisible ? kSidebarWidth : 0);
    const int canvasWidth = std::max(0, sidebarLeft);
    const int canvasBottom = static_cast<int>(client.bottom);
    HBRUSH canvasBrush = CreateSolidBrush(colors::canvas);
    RECT canvasRect{0, kToolbarHeight, canvasWidth, canvasBottom};
    FillRect(dc, &canvasRect, canvasBrush);
    DeleteObject(canvasBrush);

    if (sidebarVisible) {
        HBRUSH panelBrush = CreateSolidBrush(colors::panel);
        RECT panelRect{sidebarLeft, kToolbarHeight, client.right, client.bottom};
        FillRect(dc, &panelRect, panelBrush);
        DeleteObject(panelBrush);
    }

    HBRUSH toolbarBrush = CreateSolidBrush(colors::toolbar);
    RECT toolbarRect{0, 0, client.right, kToolbarHeight};
    FillRect(dc, &toolbarRect, toolbarBrush);
    DeleteObject(toolbarBrush);

    if (sidebarVisible) {
        HPEN separator = CreatePen(PS_SOLID, 1, colors::border);
        HGDIOBJ oldPen = SelectObject(dc, separator);
        MoveToEx(dc, sidebarLeft, kToolbarHeight, nullptr);
        LineTo(dc, sidebarLeft, client.bottom);
        SelectObject(dc, oldPen);
        DeleteObject(separator);
    }

    SetBkMode(dc, TRANSPARENT);
    int gridWorldSpacing = 28;
    while (gridWorldSpacing * zoom < 14.0) {
        gridWorldSpacing *= 2;
    }
    const double firstGridWorldX =
        20 + std::ceil((scrollX - 20.0) / gridWorldSpacing) * gridWorldSpacing;
    const double firstGridWorldY =
        kToolbarHeight + 20 +
        std::ceil((scrollY - 20.0) / gridWorldSpacing) * gridWorldSpacing;
    for (double worldY = firstGridWorldY; ; worldY += gridWorldSpacing) {
        const int y = static_cast<int>(std::lround(
            kToolbarHeight + (worldY - kToolbarHeight - scrollY) * zoom));
        if (y >= canvasBottom) {
            break;
        }
        if (y < kToolbarHeight) {
            continue;
        }
        for (double worldX = firstGridWorldX; ; worldX += gridWorldSpacing) {
            const int x = static_cast<int>(
                std::lround((worldX - scrollX) * zoom));
            if (x >= canvasWidth) {
                break;
            }
            if (x >= 0) {
                SetPixelV(dc, x, y, colors::grid);
            }
        }
    }

    SetTextColor(dc, colors::text);
    RECT titleRect{16, 7, 170, 32};
    DrawTextA(dc, "CFLAP++", -1, &titleRect,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    const int savedDc = SaveDC(dc);
    IntersectClipRect(dc, 0, kToolbarHeight, canvasWidth, canvasBottom);
    const int fontHeight = std::max(8, scaled(14, zoom));
    HFONT zoomFont = CreateFontA(
        -fontHeight, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");
    HGDIOBJ previousFont = nullptr;
    if (zoomFont != nullptr) {
        previousFont = SelectObject(dc, zoomFont);
        if (previousFont == nullptr || previousFont == HGDI_ERROR) {
            DeleteObject(zoomFont);
            zoomFont = nullptr;
            previousFont = nullptr;
        }
    }
    const double viewLeft = scrollX;
    const double viewTop = kToolbarHeight + scrollY;
    const double viewRight = viewLeft + canvasWidth / zoom;
    const double viewBottom = viewTop + (canvasBottom - kToolbarHeight) / zoom;
    const RenderResources resources(zoom);
    for (std::size_t index = 0; index < automaton.transitions.size(); ++index) {
        if (!transitionIntersectsViewport(
                automaton, automaton.transitions[index], viewLeft, viewTop,
                viewRight, viewBottom)) {
            continue;
        }
        drawTransition(dc, automaton, automaton.transitions[index],
                       static_cast<int>(index) == selectedTransition,
                       scrollX, scrollY, zoom, resources);
    }
    for (std::size_t index = 0; index < automaton.states.size(); ++index) {
        const auto& state = automaton.states[index];
        if (stateIntersectsViewport(
                state, automaton.startState == static_cast<int>(index),
                viewLeft, viewTop, viewRight, viewBottom)) {
            drawState(dc, automaton, index, selectedState, scrollX, scrollY,
                      zoom, resources);
        }
    }
    if (previousFont != nullptr) {
        SelectObject(dc, previousFont);
        DeleteObject(zoomFont);
    }

    if (placingState) {
        SetTextColor(dc, colors::accent);
        RECT hint{18, kToolbarHeight + 12, canvasWidth - 15, kToolbarHeight + 40};
        DrawTextA(dc, "Click the canvas to place a state.",
                  -1, &hint, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    } else if (addingTransition) {
        SetTextColor(dc, colors::accent);
        RECT hint{18, kToolbarHeight + 12, canvasWidth - 15, kToolbarHeight + 40};
        DrawTextA(dc, transitionFrom >= 0
                          ? "Drag to another state to add the transition."
                          : "Click and drag from a state to add a transition.",
                  -1, &hint, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        if (transitionFrom >= 0 &&
            static_cast<std::size_t>(transitionFrom) < automaton.states.size()) {
            const auto& from =
                automaton.states[static_cast<std::size_t>(transitionFrom)];
            const POINT fromPoint =
                worldToCanvas(from.x, from.y, scrollX, scrollY, zoom);
            HGDIOBJ oldPen = SelectObject(dc, resources.previewPen);
            MoveToEx(dc, fromPoint.x, fromPoint.y, nullptr);
            LineTo(dc, transitionCursor.x, transitionCursor.y);
            drawArrowHead(dc, transitionCursor,
                          transitionCursor.x - fromPoint.x,
                          transitionCursor.y - fromPoint.y,
                          resources.selectedArrowBrush,
                          resources.selectedArrowPen, zoom);
            SelectObject(dc, oldPen);
        }
    } else if (automaton.states.empty()) {
        SetTextColor(dc, colors::mutedText);
        RECT hint{40, kToolbarHeight + 40, canvasWidth - 40, kToolbarHeight + 82};
        DrawTextA(dc, "Place State to add a state. Wheel zooms; Pan or middle-drag moves the canvas.",
                  -1, &hint, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    } else {
        SetTextColor(dc, colors::mutedText);
        RECT hint{18, kToolbarHeight + 12, canvasWidth - 15, kToolbarHeight + 40};
        DrawTextA(dc, "Double-click to edit. Wheel zooms; Pan or middle-drag moves the canvas.",
                  -1, &hint, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    }
    RestoreDC(dc, savedDc);
}

} // namespace cflap::ui
