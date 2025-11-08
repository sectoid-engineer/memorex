#define UNICODE
#define _UNICODE
#include <windows.h>
#include <shellapi.h>
#include <vector>
#include <string>
#include "yaml-cpp/yaml.h"
#include <fstream>

struct CommandEntry {
    std::wstring command;
    std::wstring description;
};

struct Colors {
    COLORREF window_bg;
    COLORREF searchbox_bg;
    COLORREF listbox_bg;
    COLORREF text_color;
    COLORREF highlight_fg;
    COLORREF highlight_bg;
};

Colors g_colors;
std::vector<CommandEntry> g_commands;
std::vector<CommandEntry> g_filtered_commands;

#define WM_TRAYICON (WM_USER + 1)
#define ID_TRAYICON 1
#define ID_EXIT 2
#define ID_HOTKEY 3
#define IDC_SEARCH_EDIT 101
#define IDC_RESULTS_LISTBOX 102

HWND g_hSearchEdit;
HWND g_hResultsListbox;
HFONT g_hFont;

void LoadCommands();
void LoadColors();
void PopulateListbox(const std::vector<CommandEntry>& commands);

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
void AddTrayIcon(HWND hwnd);
void RemoveTrayIcon(HWND hwnd);
void ShowContextMenu(HWND hwnd, POINT pt);

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PWSTR pCmdLine, int nCmdShow)
{
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    LoadCommands();
    LoadColors();
    // Register the window class.
    const wchar_t CLASS_NAME[]  = L"Main Window Class";
    
    WNDCLASSW wc = { };

    wc.lpfnWndProc   = WindowProc;
    wc.hInstance     = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hIcon = LoadIcon(NULL, IDI_WINLOGO);

    RegisterClassW(&wc);

    g_hFont = CreateFontW(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_MODERN, L"Consolas");

    // Create the window.

    HWND hwnd = CreateWindowExW(
        0,                              // Optional window styles.
        CLASS_NAME,                     // Window class
        L"Memorex",    // Window text
        WS_OVERLAPPEDWINDOW,            // Window style

        // Size and position
        CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,

        NULL,       // Parent window    
        NULL,       // Menu
        hInstance,  // Instance handle
        NULL        // Additional application data
        );

    if (hwnd == NULL)
    {
        return 0;
    }

    AddTrayIcon(hwnd);

    RegisterHotKey(hwnd, ID_HOTKEY, MOD_CONTROL | MOD_SHIFT, 'M');

    // Do not show the main window initially
    // ShowWindow(hwnd, nCmdShow);

    // Run the message loop.

    MSG msg = { };
    while (GetMessage(&msg, NULL, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return 0;
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    switch (uMsg)
    {
    case WM_CREATE:
        {
            g_hSearchEdit = CreateWindowW(L"EDIT", L"",
                WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
                10, 10, 300, 25,
                hwnd, (HMENU)IDC_SEARCH_EDIT, NULL, NULL);
            SendMessage(g_hSearchEdit, WM_SETFONT, (WPARAM)g_hFont, TRUE);

            g_hResultsListbox = CreateWindowW(L"LISTBOX", L"",
                WS_CHILD | WS_VISIBLE | WS_BORDER | LBS_NOTIFY | LBS_OWNERDRAWFIXED | LBS_HASSTRINGS,
                10, 45, 300, 200,
                hwnd, (HMENU)IDC_RESULTS_LISTBOX, NULL, NULL);
            SendMessage(g_hResultsListbox, WM_SETFONT, (WPARAM)g_hFont, TRUE);
            
            PopulateListbox(g_commands);
        }
        return 0;

    case WM_SIZE:
        {
            RECT rcClient;
            GetClientRect(hwnd, &rcClient);
            MoveWindow(g_hSearchEdit, 10, 10, rcClient.right - 20, 25, TRUE);
            MoveWindow(g_hResultsListbox, 10, 45, rcClient.right - 20, rcClient.bottom - 55, TRUE);
        }
        return 0;

    case WM_DESTROY:
        DeleteObject(g_hFont);
        UnregisterHotKey(hwnd, ID_HOTKEY);
        RemoveTrayIcon(hwnd);
        PostQuitMessage(0);
        return 0;

    case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            HBRUSH hbr = CreateSolidBrush(g_colors.window_bg);
            FillRect(hdc, &ps.rcPaint, hbr);
            DeleteObject(hbr);
            EndPaint(hwnd, &ps);
        }
        return 0;

    case WM_TRAYICON:
        switch (lParam)
        {
        case WM_LBUTTONUP:
            ShowWindow(hwnd, SW_RESTORE);
            SetForegroundWindow(hwnd);
            break;
        case WM_RBUTTONUP:
            POINT pt;
            GetCursorPos(&pt);
            ShowContextMenu(hwnd, pt);
            break;
        }
        return 0;

    case WM_HOTKEY:
        if (wParam == ID_HOTKEY)
        {
            if (IsWindowVisible(hwnd))
            {
                ShowWindow(hwnd, SW_HIDE);
            }
            else
            {
                ShowWindow(hwnd, SW_RESTORE);
                SetForegroundWindow(hwnd);
            }
        }
        return 0;
    
    case WM_COMMAND:
        switch (HIWORD(wParam))
        {
        case EN_CHANGE:
            if (LOWORD(wParam) == IDC_SEARCH_EDIT)
            {
                wchar_t query[256];
                GetWindowTextW(g_hSearchEdit, query, 256);
                std::wstring wquery(query);

                std::vector<CommandEntry> filtered_commands;
                if (wquery.empty())
                {
                    g_filtered_commands = g_commands;
                }
                else
                {
                    g_filtered_commands.clear();
                    for (const auto& entry : g_commands)
                    {
                        if (entry.description.find(wquery) != std::wstring::npos || entry.command.find(wquery) != std::wstring::npos)
                        {
                            g_filtered_commands.push_back(entry);
                        }
                    }
                }
                PopulateListbox(g_filtered_commands);
            }
            break;
        
        case LBN_DBLCLK:
            if (LOWORD(wParam) == IDC_RESULTS_LISTBOX)
            {
                int selected_index = SendMessage(g_hResultsListbox, LB_GETCURSEL, 0, 0);
                if (selected_index != LB_ERR)
                {
                    const std::wstring& command_to_copy = g_filtered_commands[selected_index].command;
                    
                    if (OpenClipboard(hwnd))
                    {
                        EmptyClipboard();
                        HGLOBAL hg = GlobalAlloc(GMEM_MOVEABLE, (command_to_copy.size() + 1) * sizeof(wchar_t));
                        if (hg)
                        {
                            memcpy(GlobalLock(hg), command_to_copy.c_str(), (command_to_copy.size() + 1) * sizeof(wchar_t));
                            GlobalUnlock(hg);
                            SetClipboardData(CF_UNICODETEXT, hg);
                        }
                        CloseClipboard();
                    }
                    ShowWindow(hwnd, SW_HIDE);
                }
            }
            break;
        }

        switch (LOWORD(wParam))
        {
        case ID_EXIT:
            DestroyWindow(hwnd);
            break;
        }
        return 0;

    case WM_DRAWITEM:
        {
            LPDRAWITEMSTRUCT pdis = (LPDRAWITEMSTRUCT)lParam;

            if (pdis->CtlID == IDC_RESULTS_LISTBOX)
            {
                if (pdis->itemID == -1)
                {
                    return TRUE;
                }

                // Get the item text
                wchar_t buffer[512];
                SendMessage(pdis->hwndItem, LB_GETTEXT, pdis->itemID, (LPARAM)buffer);
                std::wstring text(buffer);

                // Set colors
                COLORREF textColor = g_colors.text_color;
                COLORREF bgColor = g_colors.listbox_bg;

                if (pdis->itemState & ODS_SELECTED)
                {
                    textColor = GetSysColor(COLOR_HIGHLIGHTTEXT);
                    bgColor = GetSysColor(COLOR_HIGHLIGHT);
                }

                // Fill the background
                HBRUSH hbr = CreateSolidBrush(bgColor);
                FillRect(pdis->hDC, &pdis->rcItem, hbr);
                DeleteObject(hbr);

                // Set text color and background mode
                SetTextColor(pdis->hDC, textColor);
                SetBkMode(pdis->hDC, TRANSPARENT);

                // Find the command part
                size_t open_bracket = text.find(L"[");
                if (open_bracket != std::wstring::npos)
                {
                    // Draw description
                    std::wstring description = text.substr(0, open_bracket);
                    DrawTextW(pdis->hDC, description.c_str(), -1, &pdis->rcItem, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

                    // Draw space
                    SIZE descSize;
                    GetTextExtentPoint32W(pdis->hDC, description.c_str(), description.length(), &descSize);
                    RECT spaceRect = pdis->rcItem;
                    spaceRect.left += descSize.cx;
                    DrawTextW(pdis->hDC, L" ", 1, &spaceRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

                    // Draw command
                    std::wstring command = text.substr(open_bracket);
                    
                    SIZE spaceSize;
                    GetTextExtentPoint32W(pdis->hDC, L" ", 1, &spaceSize);

                    RECT commandRect = pdis->rcItem;
                    commandRect.left += descSize.cx + spaceSize.cx;

                    // Set command colors
                    SetTextColor(pdis->hDC, g_colors.highlight_fg);
                    SetBkColor(pdis->hDC, g_colors.highlight_bg);
                    SetBkMode(pdis->hDC, OPAQUE);

                    DrawTextW(pdis->hDC, command.c_str(), -1, &commandRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                }
                else
                {
                    DrawTextW(pdis->hDC, text.c_str(), -1, &pdis->rcItem, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                }

                // Draw focus rectangle if needed
                if (pdis->itemState & ODS_FOCUS)
                {
                    DrawFocusRect(pdis->hDC, &pdis->rcItem);
                }

                return TRUE;
            }
        }
        break;

    case WM_CTLCOLORSTATIC:
        {
            HDC hdcStatic = (HDC)wParam;
            HWND hwndStatic = (HWND)lParam;

            if (hwndStatic == g_hSearchEdit)
            {
                SetTextColor(hdcStatic, g_colors.text_color);
                SetBkColor(hdcStatic, g_colors.searchbox_bg);
                return (INT_PTR)CreateSolidBrush(g_colors.searchbox_bg);
            }
            else if (hwndStatic == g_hResultsListbox)
            {
                SetTextColor(hdcStatic, g_colors.text_color);
                SetBkColor(hdcStatic, g_colors.listbox_bg);
                return (INT_PTR)CreateSolidBrush(g_colors.listbox_bg);
            }
        }
        break;

    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;

    }
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

void AddTrayIcon(HWND hwnd)
{
    NOTIFYICONDATAW nid = { sizeof(nid) };
    nid.hWnd = hwnd;
    nid.uID = ID_TRAYICON;
    nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    nid.uCallbackMessage = WM_TRAYICON;
    nid.hIcon = LoadIcon(NULL, IDI_WINLOGO);
    wcscpy_s(nid.szTip, L"Memorex");
    Shell_NotifyIconW(NIM_ADD, &nid);
}

void RemoveTrayIcon(HWND hwnd)
{
    NOTIFYICONDATAW nid = { sizeof(nid) };
    nid.hWnd = hwnd;
    nid.uID = ID_TRAYICON;
    Shell_NotifyIconW(NIM_DELETE, &nid);
}

void ShowContextMenu(HWND hwnd, POINT pt)
{
    HMENU hMenu = CreatePopupMenu();
    InsertMenuW(hMenu, -1, MF_BYPOSITION | MF_STRING, ID_EXIT, L"Exit");
    SetForegroundWindow(hwnd);
    TrackPopupMenu(hMenu, TPM_BOTTOMALIGN | TPM_LEFTALIGN, pt.x, pt.y, 0, hwnd, NULL);
    DestroyMenu(hMenu);
}

void LoadCommands()
{
    try
    {
        YAML::Node root = YAML::LoadFile("commands.yaml");
        for (const auto& category : root)
        {
            for (const auto& cmd : category["commands"])
            {
                std::string command = cmd["command"].as<std::string>();
                std::string description = cmd["description"].as<std::string>();
                g_commands.push_back({std::wstring(command.begin(), command.end()), std::wstring(description.begin(), description.end())});
            }
        }
    }
    catch (const YAML::Exception& e)
    {
        MessageBoxA(NULL, e.what(), "YAML Error", MB_OK);
    }
}

void LoadColors()
{
    try
    {
        YAML::Node root = YAML::LoadFile("config.yaml");
        g_colors.window_bg = std::stoul(root["window_bg"].as<std::string>(), nullptr, 16);
        g_colors.searchbox_bg = std::stoul(root["searchbox_bg"].as<std::string>(), nullptr, 16);
        g_colors.listbox_bg = std::stoul(root["listbox_bg"].as<std::string>(), nullptr, 16);
        g_colors.text_color = std::stoul(root["text_color"].as<std::string>(), nullptr, 16);
        g_colors.highlight_fg = std::stoul(root["highlight_fg"].as<std::string>(), nullptr, 16);
        g_colors.highlight_bg = std::stoul(root["highlight_bg"].as<std::string>(), nullptr, 16);
    }
    catch (const YAML::Exception& e)
    {
        MessageBoxA(NULL, e.what(), "YAML Error", MB_OK);
    }
}

void PopulateListbox(const std::vector<CommandEntry>& commands)
{
    SendMessage(g_hResultsListbox, LB_RESETCONTENT, 0, 0);
    for (const auto& entry : commands)
    {
        std::wstring text = entry.description + L"[" + entry.command + L"]";
        SendMessage(g_hResultsListbox, LB_ADDSTRING, 0, (LPARAM)text.c_str());
    }
    g_filtered_commands = commands;
}
