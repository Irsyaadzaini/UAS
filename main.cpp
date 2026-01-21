/**
 * Family Tree Viewer - ROBUST LOADING VERSION
 *
 * FIXES:
 * - Uses standard std::ifstream (bypasses Unicode BOM issues).
 * - Works with CSVs saved in Excel, Notepad (ANSI), or UTF-8.
 * - Detailed Console Debugging.
 */

// 1. PREVENT WINDOWS MACROS
#define NOMINMAX

#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <vector>
#include <string>
#include <map>
#include <set>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <iostream>

// -----------------------------------------------------------------------------
// CONFIGURATION
// -----------------------------------------------------------------------------
const int BOX_WIDTH = 120;
const int BOX_HEIGHT = 60;
const int V_GAP = 100;
const int H_GAP = 30;
const int SPOUSE_GAP = 20;

const COLORREF COL_CANVAS = RGB(250, 250, 252);
const COLORREF COL_BOX_FEM = RGB(252, 126, 177);
const COLORREF COL_BOX_MALE = RGB(151, 202, 252);
const COLORREF COL_LINE = RGB(100, 100, 100);
const COLORREF COL_LINE_EX = RGB(220, 80, 80);

const std::string DATA_FILE_A = "Family.csv"; // ANSI Filename

// -----------------------------------------------------------------------------
// DATA STRUCTURES
// -----------------------------------------------------------------------------
struct Person {
    int id = 0;
    std::wstring name;
    std::wstring role;
    std::wstring gender;
    int fatherId = 0;
    int motherId = 0;
    std::vector<int> spouses;
    std::set<int> exSpouses;

    int x = 0;
    int y = 0;
    bool placed = false;
    int subtreeWidth = 0;
};

class DataModel {
public:
    std::vector<Person> people;
    std::map<int, size_t> idToIndex;
    FILETIME lastWriteTime = {0, 0};
    int maxX = 0;
    int maxY = 0;

    void Clear() {
        people.clear();
        idToIndex.clear();
        maxX = 0;
        maxY = 0;
    }

    Person* Get(int id) {
        auto it = idToIndex.find(id);
        if (it != idToIndex.end()) {
            return &people[it->second];
        }
        return nullptr;
    }
};

DataModel g_Model;

// -----------------------------------------------------------------------------
// HELPERS
// -----------------------------------------------------------------------------
class GdiObj {
    HGDIOBJ m_hOld;
    HDC m_hDC;
public:
    GdiObj(HDC hdc, HGDIOBJ hObj) : m_hDC(hdc) { m_hOld = SelectObject(hdc, hObj); }
    ~GdiObj() { SelectObject(m_hDC, m_hOld); }
};

// Convert ANSI/UTF-8 std::string to Windows std::wstring
std::wstring ToWString(const std::string& str) {
    if (str.empty()) return L"";
    int size_needed = MultiByteToWideChar(CP_ACP, 0, &str[0], (int)str.size(), NULL, 0);
    std::wstring wstrTo(size_needed, 0);
    MultiByteToWideChar(CP_ACP, 0, &str[0], (int)str.size(), &wstrTo[0], size_needed);
    return wstrTo;
}

int SafeToInt(const std::string& s) {
    if (s.empty()) return 0;
    try { return std::stoi(s); } catch (...) { return 0; }
}

// -----------------------------------------------------------------------------
// ROBUST DATA LOADING
// -----------------------------------------------------------------------------
void LoadData() {
    // Check file timestamp
    WIN32_FILE_ATTRIBUTE_DATA fileInfo;
    if (GetFileAttributesExA(DATA_FILE_A.c_str(), GetFileExInfoStandard, &fileInfo)) {
        if (CompareFileTime(&g_Model.lastWriteTime, &fileInfo.ftLastWriteTime) == 0) return;
        g_Model.lastWriteTime = fileInfo.ftLastWriteTime;
    } else {
        std::cout << "[ERROR] File not found: " << DATA_FILE_A << "\n";
        return;
    }

    g_Model.Clear();

    // USE STANDARD IFSTREAM (Byte Stream) - Works with all formats
    std::ifstream file(DATA_FILE_A);

    if (!file.is_open()) {
        std::cout << "[ERROR] Could not open file stream!\n";
        return;
    }

    std::cout << "[INFO] File opened. Reading lines...\n";

    std::string line;
    int lineNum = 0;
    while (std::getline(file, line)) {
        lineNum++;
        // Remove carriage return \r if present (common in Windows)
        if (!line.empty() && line.back() == '\r') line.pop_back();

        // Skip empty lines
        if (line.empty()) continue;

        std::stringstream ss(line);
        std::string item;
        Person p;

        // 1. ID
        std::getline(ss, item, ',');
        p.id = SafeToInt(item);

        // Skip headers or bad lines
        if (p.id == 0) {
            std::cout << "[SKIP] Line " << lineNum << ": '" << line << "' (Not an ID)\n";
            continue;
        }

        // 2. Name
        std::getline(ss, item, ','); p.name = ToWString(item);
        // 3. Role
        std::getline(ss, item, ','); p.role = ToWString(item);
        // 4. Gender
        std::getline(ss, item, ','); p.gender = ToWString(item);
        // 5. Father
        std::getline(ss, item, ','); p.fatherId = SafeToInt(item);
        // 6. Mother
        std::getline(ss, item, ','); p.motherId = SafeToInt(item);

        // 7. Spouses
        if (std::getline(ss, item, ',')) {
            std::stringstream ssSpouse(item);
            std::string token;
            while (std::getline(ssSpouse, token, '|')) {
                if (token.empty()) continue;
                bool isEx = (token.back() == 'x' || token.back() == 'X');
                if (isEx) token.pop_back();

                int spId = SafeToInt(token);
                if (spId != 0) {
                    p.spouses.push_back(spId);
                    if (isEx) p.exSpouses.insert(spId);
                }
            }
        }

        g_Model.people.push_back(p);
        g_Model.idToIndex[p.id] = g_Model.people.size() - 1;

        std::cout << "[LOAD] OK - ID:" << p.id << "\n";
    }

    std::cout << "[STATUS] Finished. Loaded " << g_Model.people.size() << " people.\n";
}

// -----------------------------------------------------------------------------
// LAYOUT ENGINE (UNCHANGED)
// -----------------------------------------------------------------------------
std::vector<int> GetChildren(int fatherId, int motherId) {
    std::vector<int> children;
    for (const auto& p : g_Model.people) {
        if (fatherId != 0 && motherId != 0) {
            if (p.fatherId == fatherId && p.motherId == motherId) children.push_back(p.id);
        }
        else if (fatherId != 0) {
            if (p.fatherId == fatherId && (p.motherId == 0)) children.push_back(p.id);
        }
        else if (motherId != 0) {
            if (p.motherId == motherId && (p.fatherId == 0)) children.push_back(p.id);
        }
    }
    return children;
}

int CalculateSubtreeWidth(int personId) {
    Person* p = g_Model.Get(personId);
    if (!p) return 0;

    int spouseCount = (int)p->spouses.size();
    int parentsBlockWidth = BOX_WIDTH + (spouseCount * (BOX_WIDTH + SPOUSE_GAP));
    int childrenTotalWidth = 0;

    for (int spId : p->spouses) {
        int f = (p->gender == L"M") ? p->id : spId;
        int m = (p->gender == L"M") ? spId : p->id;
        auto children = GetChildren(f, m);
        for (int childId : children) {
            childrenTotalWidth += CalculateSubtreeWidth(childId) + H_GAP;
        }
    }

    int f = (p->gender == L"M") ? p->id : 0;
    int m = (p->gender == L"F") ? p->id : 0;
    if (f != 0 || m != 0) {
         auto singleChildren = GetChildren(f, m);
         for (int childId : singleChildren) {
             childrenTotalWidth += CalculateSubtreeWidth(childId) + H_GAP;
         }
    }

    if (childrenTotalWidth > 0) childrenTotalWidth -= H_GAP;
    p->subtreeWidth = std::max(parentsBlockWidth, childrenTotalWidth);
    return p->subtreeWidth;
}

void PositionSubtree(int personId, int x, int y) {
    Person* p = g_Model.Get(personId);
    if (!p || p->placed) return;

    p->y = y;
    p->placed = true;

    int spouseCount = (int)p->spouses.size();
    int parentsBlockWidth = BOX_WIDTH + (spouseCount * (BOX_WIDTH + SPOUSE_GAP));
    int currentX = x + (p->subtreeWidth / 2) - (parentsBlockWidth / 2);

    p->x = currentX;

    int spouseStartX = currentX + BOX_WIDTH + SPOUSE_GAP;
    for (int spId : p->spouses) {
        Person* sp = g_Model.Get(spId);
        if (sp) {
            sp->x = spouseStartX;
            sp->y = y;
            sp->placed = true;
            spouseStartX += BOX_WIDTH + SPOUSE_GAP;
        }
    }

    int childStartX = x;
    auto LayoutBatch = [&](const std::vector<int>& kids) {
        for (int childId : kids) {
            Person* child = g_Model.Get(childId);
            if(child) {
                PositionSubtree(childId, childStartX, y + V_GAP);
                childStartX += child->subtreeWidth + H_GAP;
            }
        }
    };

    for (int spId : p->spouses) {
        int f = (p->gender == L"M") ? p->id : spId;
        int m = (p->gender == L"M") ? spId : p->id;
        LayoutBatch(GetChildren(f, m));
    }

    int f = (p->gender == L"M") ? p->id : 0;
    int m = (p->gender == L"F") ? p->id : 0;
    LayoutBatch(GetChildren(f, m));
}

void RecalculateLayout() {
    for (auto& p : g_Model.people) {
        p.placed = false;
        p.subtreeWidth = 0;
    }
    g_Model.maxX = 0;
    g_Model.maxY = 0;

    int currentRootX = 50;
    int startY = 50;

    for (auto& p : g_Model.people) {
        // Find roots (no parents)
        if (p.fatherId == 0 && p.motherId == 0 && !p.placed) {
            bool isLeader = true;
            // Prevent duplicate drawing: only the spouse with smaller ID (or no spouse) initiates layout
            for(int spId : p.spouses) {
                if(spId < p.id) { isLeader = false; break; }
            }

            if (isLeader) {
                std::cout << "[LAYOUT] Positioning Root: " << p.id << "\n";
                int w = CalculateSubtreeWidth(p.id);
                PositionSubtree(p.id, currentRootX, startY);
                currentRootX += w + H_GAP + 50;
            }
        }
    }

    for (const auto& p : g_Model.people) {
        if (p.placed) {
            g_Model.maxX = std::max(g_Model.maxX, p.x + BOX_WIDTH);
            g_Model.maxY = std::max(g_Model.maxY, p.y + BOX_HEIGHT);
        }
    }
    g_Model.maxX += 50;
    g_Model.maxY += 50;
}

// -----------------------------------------------------------------------------
// RENDERING
// -----------------------------------------------------------------------------
void DrawBox(HDC hdc, Person* p) {
    if(!p->placed) return;

    RECT rc = { p->x, p->y, p->x + BOX_WIDTH, p->y + BOX_HEIGHT };

    RECT rcShadow = rc; OffsetRect(&rcShadow, 4, 4);
    HBRUSH hShadow = CreateSolidBrush(RGB(220, 220, 220));
    FillRect(hdc, &rcShadow, hShadow);
    DeleteObject(hShadow);

    COLORREF bgCol = (p->gender == L"F" || p->gender == L"f") ? COL_BOX_FEM : COL_BOX_MALE;
    HBRUSH hBg = CreateSolidBrush(bgCol);
    FillRect(hdc, &rc, hBg);
    DeleteObject(hBg);

    FrameRect(hdc, &rc, (HBRUSH)GetStockObject(BLACK_BRUSH));
    SetBkMode(hdc, TRANSPARENT);

    HFONT hFontBold = CreateFont(16, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, DEFAULT_QUALITY, 0, L"Segoe UI");
    {
        GdiObj font(hdc, hFontBold);
        RECT rcText = rc; rcText.bottom -= BOX_HEIGHT/2;
        DrawText(hdc, p->name.c_str(), -1, &rcText, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
    DeleteObject(hFontBold);

    HFONT hFontNorm = CreateFont(14, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, DEFAULT_QUALITY, 0, L"Segoe UI");
    {
        GdiObj font(hdc, hFontNorm);
        RECT rcText = rc; rcText.top += BOX_HEIGHT/2;
        DrawText(hdc, p->role.c_str(), -1, &rcText, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
    DeleteObject(hFontNorm);
}

void DrawConnectors(HDC hdc) {
    HPEN hPenStd = CreatePen(PS_SOLID, 1, COL_LINE);
    HPEN hPenEx = CreatePen(PS_DOT, 1, COL_LINE_EX);
    GdiObj pen(hdc, hPenStd);

    for (auto& p : g_Model.people) {
        if (!p.placed) continue;

        POINT pCenter = { p.x + BOX_WIDTH/2, p.y + BOX_HEIGHT/2 };
        POINT pBottom = { p.x + BOX_WIDTH/2, p.y + BOX_HEIGHT };

        for (int spId : p.spouses) {
            if (spId > p.id) {
                Person* sp = g_Model.Get(spId);
                if (sp && sp->placed) {
                    bool isEx = (p.exSpouses.count(spId) > 0);
                    POINT spCenter = { sp->x + BOX_WIDTH/2, sp->y + BOX_HEIGHT/2 };

                    HGDIOBJ oldPen = SelectObject(hdc, isEx ? hPenEx : hPenStd);
                    MoveToEx(hdc, pCenter.x, pCenter.y, NULL);
                    LineTo(hdc, spCenter.x, spCenter.y);
                    SelectObject(hdc, oldPen);

                    int f = (p.gender == L"M") ? p.id : spId;
                    int m = (p.gender == L"M") ? spId : p.id;
                    auto kids = GetChildren(f, m);

                    if (!kids.empty()) {
                        int midX = (pCenter.x + spCenter.x) / 2;
                        MoveToEx(hdc, midX, pCenter.y, NULL);
                        LineTo(hdc, midX, pCenter.y + BOX_HEIGHT/2 + 15);

                        int minKidX = 100000, maxKidX = -100000;
                        for(int kId : kids) {
                             Person* k = g_Model.Get(kId);
                             if(k && k->placed) {
                                 int kCx = k->x + BOX_WIDTH/2;
                                 if(kCx < minKidX) minKidX = kCx;
                                 if(kCx > maxKidX) maxKidX = kCx;
                             }
                        }

                        if (kids.size() == 1) {
                             LineTo(hdc, midX, pBottom.y + V_GAP);
                        } else {
                             MoveToEx(hdc, minKidX, pCenter.y + BOX_HEIGHT/2 + 15, NULL);
                             LineTo(hdc, maxKidX, pCenter.y + BOX_HEIGHT/2 + 15);

                             for(int kId : kids) {
                                 Person* k = g_Model.Get(kId);
                                 if(k && k->placed) {
                                     MoveToEx(hdc, k->x + BOX_WIDTH/2, pCenter.y + BOX_HEIGHT/2 + 15, NULL);
                                     LineTo(hdc, k->x + BOX_WIDTH/2, k->y);
                                 }
                             }
                        }
                    }
                }
            }
        }

        int f = (p.gender == L"M") ? p.id : 0;
        int m = (p.gender == L"F") ? p.id : 0;
        auto singleKids = GetChildren(f, m);
        if(!singleKids.empty()) {
             MoveToEx(hdc, pBottom.x, pBottom.y, NULL);
             LineTo(hdc, pBottom.x, pBottom.y + 15);
             for(int kId : singleKids) {
                 Person* k = g_Model.Get(kId);
                 if(k && k->placed) {
                     MoveToEx(hdc, pBottom.x, pBottom.y + 15, NULL);
                     LineTo(hdc, k->x + BOX_WIDTH/2, k->y);
                 }
             }
        }
    }
    DeleteObject(hPenStd);
    DeleteObject(hPenEx);
}

// -----------------------------------------------------------------------------
// WINDOW PROCEDURE
// -----------------------------------------------------------------------------
int xScroll = 0, yScroll = 0;

void UpdateScrollBars(HWND hwnd) {
    RECT rc; GetClientRect(hwnd, &rc);
    SCROLLINFO si = { sizeof(SCROLLINFO), SIF_ALL };

    si.nMax = g_Model.maxY; si.nPage = rc.bottom; si.nPos = yScroll;
    SetScrollInfo(hwnd, SB_VERT, &si, TRUE);

    si.nMax = g_Model.maxX; si.nPage = rc.right; si.nPos = xScroll;
    SetScrollInfo(hwnd, SB_HORZ, &si, TRUE);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch(msg) {
        case WM_CREATE:
            LoadData();
            RecalculateLayout();
            SetTimer(hwnd, 1, 1000, NULL);
            break;

        case WM_TIMER:
            {
                FILETIME oldT = g_Model.lastWriteTime;
                LoadData();
                if (CompareFileTime(&oldT, &g_Model.lastWriteTime) != 0) {
                    RecalculateLayout();
                    UpdateScrollBars(hwnd);
                    InvalidateRect(hwnd, NULL, TRUE);
                }
            }
            break;

        case WM_SIZE:
            UpdateScrollBars(hwnd);
            break;

        case WM_VSCROLL:
            {
                SCROLLINFO si = { sizeof(SCROLLINFO), SIF_ALL };
                GetScrollInfo(hwnd, SB_VERT, &si);
                int oldY = yScroll;
                switch(LOWORD(wParam)) {
                    case SB_LINEUP: yScroll -= 10; break;
                    case SB_LINEDOWN: yScroll += 10; break;
                    case SB_PAGEUP: yScroll -= si.nPage; break;
                    case SB_PAGEDOWN: yScroll += si.nPage; break;
                    case SB_THUMBTRACK: yScroll = HIWORD(wParam); break;
                }
                if (yScroll < 0) yScroll = 0;
                if (yScroll > g_Model.maxY) yScroll = g_Model.maxY;
                if (yScroll != oldY) {
                    SetScrollPos(hwnd, SB_VERT, yScroll, TRUE);
                    InvalidateRect(hwnd, NULL, TRUE);
                }
            }
            break;

        case WM_HSCROLL:
            {
                SCROLLINFO si = { sizeof(SCROLLINFO), SIF_ALL };
                GetScrollInfo(hwnd, SB_HORZ, &si);
                int oldX = xScroll;
                switch(LOWORD(wParam)) {
                    case SB_LINELEFT: xScroll -= 10; break;
                    case SB_LINERIGHT: xScroll += 10; break;
                    case SB_PAGELEFT: xScroll -= si.nPage; break;
                    case SB_PAGERIGHT: xScroll += si.nPage; break;
                    case SB_THUMBTRACK: xScroll = HIWORD(wParam); break;
                }
                if (xScroll < 0) xScroll = 0;
                if (xScroll > g_Model.maxX) xScroll = g_Model.maxX;
                if (xScroll != oldX) {
                    SetScrollPos(hwnd, SB_HORZ, xScroll, TRUE);
                    InvalidateRect(hwnd, NULL, TRUE);
                }
            }
            break;

        case WM_PAINT:
            {
                PAINTSTRUCT ps;
                HDC hdc = BeginPaint(hwnd, &ps);
                RECT rc; GetClientRect(hwnd, &rc);

                HDC memDC = CreateCompatibleDC(hdc);
                HBITMAP memBM = CreateCompatibleBitmap(hdc, rc.right, rc.bottom);
                HBITMAP oldBM = (HBITMAP)SelectObject(memDC, memBM);

                HBRUSH bg = CreateSolidBrush(COL_CANVAS);
                FillRect(memDC, &rc, bg);
                DeleteObject(bg);

                int savedDC = SaveDC(memDC);
                SetGraphicsMode(memDC, GM_ADVANCED);
                XFORM xform = { 1.0f, 0, 0, 1.0f, (float)-xScroll, (float)-yScroll };
                SetWorldTransform(memDC, &xform);

                DrawConnectors(memDC);
                for (auto& p : g_Model.people) DrawBox(memDC, &p);

                RestoreDC(memDC, savedDC);
                BitBlt(hdc, 0, 0, rc.right, rc.bottom, memDC, 0, 0, SRCCOPY);

                SelectObject(memDC, oldBM); DeleteObject(memBM); DeleteDC(memDC);
                EndPaint(hwnd, &ps);
            }
            break;

        case WM_DESTROY: PostQuitMessage(0); break;
        default: return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}

// -----------------------------------------------------------------------------
// MAIN ENTRY
// -----------------------------------------------------------------------------
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    // OPEN DEBUG CONSOLE
    AllocConsole();
    FILE* fp; freopen_s(&fp, "CONOUT$", "w", stdout);
    std::cout << "Family Tree Debugger Started...\n";

    const wchar_t CLASS_NAME[] = L"FamilyTreeClass";
    WNDCLASS wc = { };
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW+1);
    RegisterClass(&wc);

    HWND hwnd = CreateWindowEx(
        0, CLASS_NAME, L"Family Tree Viewer",
        WS_OVERLAPPEDWINDOW | WS_VSCROLL | WS_HSCROLL,
        CW_USEDEFAULT, CW_USEDEFAULT, 1024, 768,
        NULL, NULL, hInstance, NULL
    );

    if (hwnd == NULL) return 0;

    // Create example file if missing
    std::ifstream check(DATA_FILE_A);
    if (!check.good()) {
        std::ofstream out(DATA_FILE_A);
        out << "ID,Name,Role,Gender,FatherID,MotherID,SpouseID\n";
        out << "1,Grandpa,Root,M,0,0,2\n";
        out << "2,Grandma,Root,F,0,0,1\n";
        out.close();

        char buf[MAX_PATH]; GetCurrentDirectoryA(MAX_PATH, buf);
        std::cout << "[INIT] Created file at: " << buf << "\\" << DATA_FILE_A << "\n";
    }
    check.close();

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg = { };
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return 0;
}
