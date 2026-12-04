#define UNICODE
#define _UNICODE
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>

#include "rescuegrid/CityGrid.h"
#include "rescuegrid/RescueManager.h"
#include "rescuegrid/SimulationEngine.h"
#include "rescuegrid/RoutePlanner.h"

#include <algorithm>
#include <array>
#include <string>
#include <utility>
#include <vector>

namespace {

constexpr int kGridWidth = 20;
constexpr int kGridHeight = 12;
constexpr COLORREF kBackground = RGB(10, 17, 29);
constexpr COLORREF kPanel = RGB(17, 28, 43);
constexpr COLORREF kCard = RGB(23, 38, 56);
constexpr COLORREF kBorder = RGB(39, 57, 77);
constexpr COLORREF kText = RGB(233, 240, 247);
constexpr COLORREF kMuted = RGB(142, 160, 180);
constexpr COLORREF kGreen = RGB(36, 201, 143);
constexpr COLORREF kBlue = RGB(63, 181, 226);
constexpr COLORREF kRed = RGB(239, 91, 101);
constexpr COLORREF kAmber = RGB(239, 177, 76);

std::wstring ToWide(const std::string& value) {
    if (value.empty()) {
        return {};
    }
    const int size = MultiByteToWideChar(CP_UTF8, 0, value.c_str(), -1, nullptr, 0);
    if (size <= 1) {
        return std::wstring(value.begin(), value.end());
    }
    std::wstring result(static_cast<std::size_t>(size), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, value.c_str(), -1, result.data(), size);
    result.pop_back();
    return result;
}

void Fill(HDC dc, const RECT& rect, COLORREF color) {
    HBRUSH brush = CreateSolidBrush(color);
    FillRect(dc, &rect, brush);
    DeleteObject(brush);
}

void Card(HDC dc, const RECT& rect, COLORREF fill, COLORREF border, int radius = 12) {
    HBRUSH brush = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, 1, border);
    HGDIOBJ oldBrush = SelectObject(dc, brush);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    RoundRect(dc, rect.left, rect.top, rect.right, rect.bottom, radius, radius);
    SelectObject(dc, oldBrush);
    SelectObject(dc, oldPen);
    DeleteObject(brush);
    DeleteObject(pen);
}

void Text(HDC dc, const std::wstring& value, RECT rect, COLORREF color,
          int size = 16, int weight = FW_NORMAL, UINT flags = DT_LEFT | DT_VCENTER | DT_SINGLELINE) {
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, color);
    HFONT font = CreateFontW(-size, 0, 0, 0, weight, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    HGDIOBJ oldFont = SelectObject(dc, font);
    DrawTextW(dc, value.c_str(), -1, &rect, flags);
    SelectObject(dc, oldFont);
    DeleteObject(font);
}

RECT MakeRect(int left, int top, int right, int bottom) {
    return RECT{left, top, right, bottom};
}

bool Hit(const RECT& rect, POINT point) {
    return PtInRect(&rect, point) != FALSE;
}

struct Layout {
    RECT leftPanel{};
    RECT mapPanel{};
    RECT incidentPanel{};
    RECT mapArea{};
    RECT tickButton{};
    RECT newButton{};
    RECT resolveButton{};
    std::vector<std::pair<RECT, std::string>> incidentRows;
};

struct AppState {
    rescuegrid::RescueManager manager;
    rescuegrid::CityGrid grid;
    rescuegrid::SimulationEngine simulation;
    std::string selectedIncidentId;
    std::string notice = "Operations console ready. Select an incident or advance the response simulation.";
    int nextIncidentNumber = 104;
    int nextSpawnIndex = 0;
    Layout layout;

    AppState() : grid(kGridWidth, kGridHeight), simulation(manager, grid) {
        seedScenario();
    }

    void seedScenario() {
        manager.registerIncident(rescuegrid::Incident("INC-100", rescuegrid::IncidentType::Fire,
                                                       4, rescuegrid::Position(4, 3)));
        manager.registerIncident(rescuegrid::Incident("INC-101", rescuegrid::IncidentType::Flood,
                                                       3, rescuegrid::Position(15, 8)));
        manager.registerIncident(rescuegrid::Incident("INC-102", rescuegrid::IncidentType::StructuralCollapse,
                                                       5, rescuegrid::Position(10, 5)));
        manager.registerIncident(rescuegrid::Incident("INC-103", rescuegrid::IncidentType::Fire,
                                                       2, rescuegrid::Position(6, 9)));

        manager.registerResponder(rescuegrid::Responder("RES-01", "Maya Lin",
            rescuegrid::ResponderSpecialization::Firefighter, rescuegrid::Position(0, 0)));
        manager.registerResponder(rescuegrid::Responder("RES-02", "Alex Mercer",
            rescuegrid::ResponderSpecialization::Paramedic, rescuegrid::Position(1, 10)));
        manager.registerResponder(rescuegrid::Responder("RES-03", "Sam Rivera",
            rescuegrid::ResponderSpecialization::RescueSpecialist, rescuegrid::Position(19, 0)));

        manager.registerVehicle(rescuegrid::RescueVehicle("VEH-01", rescuegrid::VehicleType::FireEngine,
                                                          rescuegrid::Position(0, 1)));
        manager.registerVehicle(rescuegrid::RescueVehicle("VEH-02", rescuegrid::VehicleType::Ambulance,
                                                          rescuegrid::Position(18, 10)));
        manager.registerVehicle(rescuegrid::RescueVehicle("VEH-03", rescuegrid::VehicleType::RescueVan,
                                                          rescuegrid::Position(19, 1)));

        const std::array<rescuegrid::Position, 8> blocks = {
            rescuegrid::Position(8, 2), rescuegrid::Position(8, 3), rescuegrid::Position(8, 4),
            rescuegrid::Position(12, 6), rescuegrid::Position(12, 7), rescuegrid::Position(12, 8),
            rescuegrid::Position(3, 6), rescuegrid::Position(16, 3)
        };
        for (const auto& block : blocks) {
            grid.setTraversable(block, false);
        }
        selectedIncidentId = "INC-100";
    }

    void advanceTick() {
        const rescuegrid::TickResult result = simulation.step();
        notice = "Tick " + std::to_string(result.tick) + ": " +
                 std::to_string(result.dispatchedIncidentIds.size()) + " dispatched, " +
                 std::to_string(result.waitingIncidentIds.size()) + " waiting.";
    }

    void addIncident() {
        const std::array<rescuegrid::Position, 8> locations = {
            rescuegrid::Position(2, 5), rescuegrid::Position(5, 2),
            rescuegrid::Position(9, 9), rescuegrid::Position(14, 3),
            rescuegrid::Position(17, 6), rescuegrid::Position(2, 10),
            rescuegrid::Position(11, 2), rescuegrid::Position(16, 10)
        };
        const std::array<rescuegrid::IncidentType, 3> types = {
            rescuegrid::IncidentType::Fire,
            rescuegrid::IncidentType::Flood,
            rescuegrid::IncidentType::StructuralCollapse
        };
        const auto position = locations[static_cast<std::size_t>(nextSpawnIndex) % locations.size()];
        const auto type = types[static_cast<std::size_t>(nextSpawnIndex) % types.size()];
        const std::string id = "INC-" + std::to_string(nextIncidentNumber++);
        const int severity = 2 + (nextSpawnIndex % 4);
        ++nextSpawnIndex;
        manager.registerIncident(rescuegrid::Incident(id, type, severity, position));
        selectedIncidentId = id;
        notice = "New " + manager.findIncident(id)->getTypeString() + " incident created at " +
                 manager.findIncident(id)->getPosition().toString() + ".";
    }

    void resolveSelected() {
        if (selectedIncidentId.empty()) {
            notice = "Select an incident before resolving it.";
            return;
        }
        try {
            manager.updateIncidentStatus(selectedIncidentId, rescuegrid::IncidentStatus::Resolved);
            notice = selectedIncidentId + " resolved; assigned resources returned to service.";
        } catch (const std::exception& error) {
            notice = error.what();
        }
    }
};

Layout ComputeLayout(int width, int height, const rescuegrid::RescueManager& manager) {
    Layout layout;
    const int top = 96;
    const int bottom = height - 104;
    layout.leftPanel = MakeRect(24, top, 264, bottom);
    layout.incidentPanel = MakeRect(width - 354, top, width - 24, bottom);
    layout.mapPanel = MakeRect(282, top, width - 372, bottom);
    layout.mapArea = MakeRect(layout.mapPanel.left + 22, layout.mapPanel.top + 70,
                              layout.mapPanel.right - 22, layout.mapPanel.bottom - 80);

    const int buttonWidth = 174;
    const int buttonGap = 12;
    const int buttonTop = height - 82;
    layout.tickButton = MakeRect(width - 24 - buttonWidth * 3 - buttonGap * 2,
                                 buttonTop, width - 24 - buttonWidth * 2 - buttonGap * 2,
                                 height - 24);
    layout.newButton = MakeRect(width - 24 - buttonWidth * 2 - buttonGap,
                                buttonTop, width - 24 - buttonWidth - buttonGap,
                                height - 24);
    layout.resolveButton = MakeRect(width - 24 - buttonWidth, buttonTop,
                                    width - 24, height - 24);

    int rowTop = layout.incidentPanel.top + 66;
    const int rowHeight = 78;
    for (const auto& incident : manager.getIncidents()) {
        if (rowTop + rowHeight > layout.incidentPanel.bottom - 16) {
            break;
        }
        layout.incidentRows.push_back({MakeRect(layout.incidentPanel.left + 14, rowTop,
                                                layout.incidentPanel.right - 14, rowTop + rowHeight),
                                       incident.getId()});
        rowTop += rowHeight + 8;
    }
    return layout;
}

COLORREF IncidentColor(rescuegrid::IncidentType type) {
    switch (type) {
        case rescuegrid::IncidentType::Fire: return kRed;
        case rescuegrid::IncidentType::Flood: return kBlue;
        case rescuegrid::IncidentType::StructuralCollapse: return kAmber;
        default: return kMuted;
    }
}

COLORREF StatusColor(rescuegrid::IncidentStatus status) {
    switch (status) {
        case rescuegrid::IncidentStatus::Reported: return kAmber;
        case rescuegrid::IncidentStatus::InProgress: return kBlue;
        case rescuegrid::IncidentStatus::Resolved: return kGreen;
        default: return kMuted;
    }
}

void DrawStatCard(HDC dc, RECT rect, const std::wstring& label,
                  const std::wstring& value, COLORREF accent) {
    Card(dc, rect, kCard, kBorder, 10);
    RECT bar = MakeRect(rect.left + 12, rect.top + 14, rect.left + 16, rect.bottom - 14);
    Fill(dc, bar, accent);
    Text(dc, label, MakeRect(rect.left + 27, rect.top + 10, rect.right - 8, rect.top + 34),
         kMuted, 12, FW_SEMIBOLD);
    Text(dc, value, MakeRect(rect.left + 27, rect.top + 32, rect.right - 8, rect.bottom - 8),
         kText, 24, FW_BOLD);
}

void DrawButton(HDC dc, const RECT& rect, const wchar_t* label, COLORREF fill,
                COLORREF border, COLORREF textColor = kText) {
    Card(dc, rect, fill, border, 10);
    Text(dc, label, RECT{rect.left + 8, rect.top + 2, rect.right - 8, rect.bottom - 2},
         textColor, 14, FW_SEMIBOLD, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

void DrawMap(HDC dc, const AppState& state, const Layout& layout) {
    const RECT area = layout.mapArea;
    const int availableWidth = area.right - area.left;
    const int availableHeight = area.bottom - area.top;
    const int cellSize = std::max(12, std::min((availableWidth - 20) / kGridWidth,
                                               (availableHeight - 20) / kGridHeight));
    const int gap = 3;
    const int mapWidth = kGridWidth * cellSize + (kGridWidth - 1) * gap;
    const int mapHeight = kGridHeight * cellSize + (kGridHeight - 1) * gap;
    const int originX = area.left + std::max(0, (availableWidth - mapWidth) / 2);
    const int originY = area.top + std::max(0, (availableHeight - mapHeight) / 2);

    const rescuegrid::Incident* selected = state.manager.findIncident(state.selectedIncidentId);
    std::vector<rescuegrid::Position> previewPath;
    if (selected && selected->getStatus() == rescuegrid::IncidentStatus::Reported) {
        const rescuegrid::RoutePlanner planner(state.grid);
        std::size_t shortest = static_cast<std::size_t>(-1);
        for (const auto& responder : state.manager.getResponders()) {
            if (!responder.isAvailable()) {
                continue;
            }
            const auto route = planner.findShortestPath(responder.getPosition(), selected->getPosition());
            if (!route.empty() && route.size() < shortest) {
                shortest = route.size();
                previewPath = route;
            }
        }
    }

    for (int y = 0; y < kGridHeight; ++y) {
        for (int x = 0; x < kGridWidth; ++x) {
            const rescuegrid::Position position(x, y);
            const int left = originX + x * (cellSize + gap);
            const int top = originY + y * (cellSize + gap);
            const RECT cell = MakeRect(left, top, left + cellSize, top + cellSize);
            COLORREF color = ((x + y) % 2 == 0) ? RGB(27, 44, 61) : RGB(25, 40, 56);
            if (!state.grid.isTraversable(position)) {
                color = RGB(32, 40, 49);
            } else if (state.grid.isHazardous(position)) {
                color = RGB(92, 49, 43);
            } else if (std::find(previewPath.begin(), previewPath.end(), position) != previewPath.end()) {
                color = RGB(29, 75, 91);
            }
            Card(dc, cell, color, RGB(40, 59, 77), 5);
        }
    }

    for (const auto& incident : state.manager.getIncidents()) {
        const auto& position = incident.getPosition();
        if (!state.grid.contains(position)) {
            continue;
        }
        const int cx = originX + position.getX() * (cellSize + gap) + cellSize / 2;
        const int cy = originY + position.getY() * (cellSize + gap) + cellSize / 2;
        const int radius = incident.getId() == state.selectedIncidentId ? 10 : 8;
        HBRUSH brush = CreateSolidBrush(incident.getStatus() == rescuegrid::IncidentStatus::Resolved
                                        ? RGB(112, 127, 141) : IncidentColor(incident.getType()));
        HPEN pen = CreatePen(PS_SOLID, incident.getId() == state.selectedIncidentId ? 3 : 1, kText);
        HGDIOBJ oldBrush = SelectObject(dc, brush);
        HGDIOBJ oldPen = SelectObject(dc, pen);
        Ellipse(dc, cx - radius, cy - radius, cx + radius, cy + radius);
        SelectObject(dc, oldBrush);
        SelectObject(dc, oldPen);
        DeleteObject(brush);
        DeleteObject(pen);
    }

    for (const auto& responder : state.manager.getResponders()) {
        const auto& position = responder.getPosition();
        if (!state.grid.contains(position)) {
            continue;
        }
        const int cx = originX + position.getX() * (cellSize + gap) + cellSize / 2;
        const int cy = originY + position.getY() * (cellSize + gap) + cellSize / 2;
        const int radius = 5;
        HBRUSH brush = CreateSolidBrush(responder.isAvailable() ? kGreen : kBlue);
        HGDIOBJ oldBrush = SelectObject(dc, brush);
        HGDIOBJ oldPen = SelectObject(dc, GetStockObject(NULL_PEN));
        Ellipse(dc, cx - radius, cy - radius, cx + radius, cy + radius);
        SelectObject(dc, oldBrush);
        SelectObject(dc, oldPen);
        DeleteObject(brush);
    }

    for (const auto& vehicle : state.manager.getVehicles()) {
        const auto& position = vehicle.getPosition();
        if (!state.grid.contains(position)) {
            continue;
        }
        const int cx = originX + position.getX() * (cellSize + gap) + cellSize / 2;
        const int cy = originY + position.getY() * (cellSize + gap) + cellSize / 2;
        const RECT marker = MakeRect(cx - 4, cy - 4, cx + 4, cy + 4);
        Fill(dc, marker, vehicle.isAvailable() ? RGB(174, 226, 255) : kBlue);
    }
}

void Paint(HWND window, AppState& state) {
    PAINTSTRUCT paint{};
    HDC dc = BeginPaint(window, &paint);
    RECT client{};
    GetClientRect(window, &client);
    const int width = client.right;
    const int height = client.bottom;
    Fill(dc, client, kBackground);

    state.layout = ComputeLayout(width, height, state.manager);
    const Layout& layout = state.layout;

    Fill(dc, MakeRect(0, 0, width, 76), RGB(14, 23, 37));
    Fill(dc, MakeRect(24, 20, 60, 56), RGB(188, 54, 66));
    Text(dc, L"R", MakeRect(24, 18, 60, 57), kText, 24, FW_BOLD,
         DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    Text(dc, L"RESCUEGRID", MakeRect(74, 12, 270, 43), kText, 21, FW_BOLD);
    Text(dc, L"EMERGENCY RESPONSE OPERATIONS", MakeRect(76, 42, 390, 62), kMuted, 10, FW_SEMIBOLD);
    Card(dc, MakeRect(width - 232, 22, width - 24, 54), RGB(20, 49, 48), RGB(36, 91, 78), 14);
    Fill(dc, MakeRect(width - 214, 32, width - 204, 42), kGreen);
    Text(dc, L"SYSTEM OPERATIONAL", MakeRect(width - 194, 25, width - 36, 50),
         RGB(163, 235, 208), 11, FW_SEMIBOLD);

    Card(dc, layout.leftPanel, kPanel, kBorder);
    Card(dc, layout.mapPanel, kPanel, kBorder);
    Card(dc, layout.incidentPanel, kPanel, kBorder);

    Text(dc, L"OPERATIONS", MakeRect(layout.leftPanel.left + 18, layout.leftPanel.top + 18,
                                     layout.leftPanel.right - 18, layout.leftPanel.top + 44),
         kText, 15, FW_BOLD);
    Text(dc, L"LIVE RESPONSE STATUS", MakeRect(layout.leftPanel.left + 18, layout.leftPanel.top + 44,
                                               layout.leftPanel.right - 18, layout.leftPanel.top + 66),
         kMuted, 10, FW_SEMIBOLD);

    int activeIncidents = 0;
    for (const auto& incident : state.manager.getIncidents()) {
        if (incident.getStatus() != rescuegrid::IncidentStatus::Resolved) {
            ++activeIncidents;
        }
    }
    DrawStatCard(dc, MakeRect(layout.leftPanel.left + 16, layout.leftPanel.top + 82,
                              layout.leftPanel.right - 16, layout.leftPanel.top + 146),
                 L"ACTIVE INCIDENTS", std::to_wstring(activeIncidents), kRed);
    DrawStatCard(dc, MakeRect(layout.leftPanel.left + 16, layout.leftPanel.top + 158,
                              layout.leftPanel.right - 16, layout.leftPanel.top + 222),
                 L"RESPONDERS READY", std::to_wstring(state.manager.getAvailableResponderCount()), kGreen);
    DrawStatCard(dc, MakeRect(layout.leftPanel.left + 16, layout.leftPanel.top + 234,
                              layout.leftPanel.right - 16, layout.leftPanel.top + 298),
                 L"VEHICLES READY", std::to_wstring(state.manager.getAvailableVehicleCount()), kBlue);
    Card(dc, MakeRect(layout.leftPanel.left + 16, layout.leftPanel.top + 316,
                      layout.leftPanel.right - 16, layout.leftPanel.top + 390), kCard, kBorder, 10);
    Text(dc, L"SIMULATION TICK", MakeRect(layout.leftPanel.left + 30, layout.leftPanel.top + 328,
                                          layout.leftPanel.right - 28, layout.leftPanel.top + 350),
         kMuted, 11, FW_SEMIBOLD);
    Text(dc, std::to_wstring(state.simulation.getTickCount()),
         MakeRect(layout.leftPanel.left + 30, layout.leftPanel.top + 350,
                  layout.leftPanel.right - 28, layout.leftPanel.top + 382), kText, 24, FW_BOLD);
    Text(dc, L"MAP LEGEND", MakeRect(layout.leftPanel.left + 18, layout.leftPanel.top + 412,
                                     layout.leftPanel.right - 18, layout.leftPanel.top + 438),
         kText, 12, FW_BOLD);
    const int legendY = layout.leftPanel.top + 450;
    const std::array<std::pair<COLORREF, const wchar_t*>, 5> legend = {{
        {kRed, L"Fire incident"}, {kBlue, L"Flood / active unit"},
        {kAmber, L"Structural incident"}, {kGreen, L"Available responder"},
        {RGB(92, 49, 43), L"Hazard area"}
    }};
    for (std::size_t index = 0; index < legend.size(); ++index) {
        const int y = legendY + static_cast<int>(index) * 30;
        Fill(dc, MakeRect(layout.leftPanel.left + 20, y + 6, layout.leftPanel.left + 32, y + 18),
             legend[index].first);
        Text(dc, legend[index].second,
             MakeRect(layout.leftPanel.left + 43, y, layout.leftPanel.right - 12, y + 27), kMuted, 11);
    }

    Text(dc, L"LIVE CITY MAP", MakeRect(layout.mapPanel.left + 20, layout.mapPanel.top + 18,
                                        layout.mapPanel.right - 20, layout.mapPanel.top + 44),
         kText, 15, FW_BOLD);
    Text(dc, L"20 x 12 RESPONSE GRID  |  SAFE ROUTES HIGHLIGHTED",
         MakeRect(layout.mapPanel.left + 20, layout.mapPanel.top + 44,
                  layout.mapPanel.right - 20, layout.mapPanel.top + 62), kMuted, 10, FW_SEMIBOLD);
    DrawMap(dc, state, layout);
    Card(dc, MakeRect(layout.mapPanel.left + 16, layout.mapPanel.bottom - 58,
                      layout.mapPanel.right - 16, layout.mapPanel.bottom - 14), RGB(21, 34, 50), kBorder, 8);
    Text(dc, ToWide(state.notice), MakeRect(layout.mapPanel.left + 30, layout.mapPanel.bottom - 53,
                                            layout.mapPanel.right - 28, layout.mapPanel.bottom - 19),
         kMuted, 11, FW_NORMAL, DT_LEFT | DT_VCENTER | DT_WORDBREAK | DT_END_ELLIPSIS);

    Text(dc, L"INCIDENT QUEUE", MakeRect(layout.incidentPanel.left + 18, layout.incidentPanel.top + 18,
                                         layout.incidentPanel.right - 18, layout.incidentPanel.top + 44),
         kText, 15, FW_BOLD);
    Text(dc, L"SELECT A CALL TO VIEW ITS LOCATION", MakeRect(layout.incidentPanel.left + 18,
         layout.incidentPanel.top + 44, layout.incidentPanel.right - 18, layout.incidentPanel.top + 62),
         kMuted, 9, FW_SEMIBOLD);
    for (const auto& row : layout.incidentRows) {
        const auto* incident = state.manager.findIncident(row.second);
        if (!incident) {
            continue;
        }
        const bool selected = incident->getId() == state.selectedIncidentId;
        Card(dc, row.first, selected ? RGB(27, 49, 68) : kCard,
             selected ? kBlue : kBorder, 9);
        Fill(dc, MakeRect(row.first.left + 12, row.first.top + 14,
                          row.first.left + 16, row.first.bottom - 14), IncidentColor(incident->getType()));
        Text(dc, ToWide(incident->getId()), MakeRect(row.first.left + 27, row.first.top + 8,
             row.first.right - 100, row.first.top + 32), kText, 13, FW_BOLD);
        const std::wstring severity = L"SEV " + std::to_wstring(incident->getSeverity());
        Text(dc, severity, MakeRect(row.first.right - 78, row.first.top + 8,
             row.first.right - 12, row.first.top + 32), IncidentColor(incident->getType()), 10, FW_BOLD,
             DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
        Text(dc, ToWide(incident->getTypeString()), MakeRect(row.first.left + 27, row.first.top + 34,
             row.first.right - 12, row.first.top + 55), kMuted, 11);
        Text(dc, ToWide(incident->getStatusString()), MakeRect(row.first.left + 27, row.first.top + 54,
             row.first.right - 12, row.first.bottom - 5), StatusColor(incident->getStatus()), 10, FW_SEMIBOLD);
    }

    DrawButton(dc, layout.tickButton, L"RUN RESPONSE TICK", RGB(24, 104, 91), RGB(40, 169, 136));
    DrawButton(dc, layout.newButton, L"NEW INCIDENT", RGB(31, 53, 75), RGB(49, 83, 113));
    DrawButton(dc, layout.resolveButton, L"RESOLVE SELECTED", RGB(70, 44, 52), RGB(142, 66, 76));
    EndPaint(window, &paint);
}

LRESULT CALLBACK WindowProcedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    AppState* state = reinterpret_cast<AppState*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    switch (message) {
        case WM_NCCREATE: {
            const auto* create = reinterpret_cast<CREATESTRUCTW*>(lParam);
            SetWindowLongPtrW(window, GWLP_USERDATA,
                              reinterpret_cast<LONG_PTR>(create->lpCreateParams));
            return TRUE;
        }
        case WM_ERASEBKGND:
            return 1;
        case WM_SIZE:
            InvalidateRect(window, nullptr, FALSE);
            return 0;
        case WM_PAINT:
            if (state) {
                Paint(window, *state);
            }
            return 0;
        case WM_LBUTTONUP: {
            if (!state) {
                return 0;
            }
            const POINT point{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
            if (Hit(state->layout.tickButton, point)) {
                state->advanceTick();
            } else if (Hit(state->layout.newButton, point)) {
                state->addIncident();
            } else if (Hit(state->layout.resolveButton, point)) {
                state->resolveSelected();
            } else {
                for (const auto& row : state->layout.incidentRows) {
                    if (Hit(row.first, point)) {
                        state->selectedIncidentId = row.second;
                        break;
                    }
                }
            }
            InvalidateRect(window, nullptr, FALSE);
            return 0;
        }
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        default:
            return DefWindowProcW(window, message, wParam, lParam);
    }
}

} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int showCommand) {
    const wchar_t* className = L"RescueGridDesktopWindow";
    WNDCLASSW windowClass{};
    windowClass.lpfnWndProc = WindowProcedure;
    windowClass.hInstance = instance;
    windowClass.lpszClassName = className;
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    windowClass.hbrBackground = nullptr;
    windowClass.style = CS_HREDRAW | CS_VREDRAW;
    if (!RegisterClassW(&windowClass)) {
        return 1;
    }

    AppState state;
    HWND window = CreateWindowExW(0, className,
        L"RescueGrid | Emergency Response Operations",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1500, 940,
        nullptr, nullptr, instance, &state);
    if (!window) {
        return 1;
    }
    ShowWindow(window, showCommand);
    UpdateWindow(window);

    MSG message{};
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    return static_cast<int>(message.wParam);
}
