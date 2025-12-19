// Win32 GUI wrapper for the automata project with "Download Output" behavior.
// - No on-screen text output.
// - After running, output is stored in memory and also written via writeOutput().
// - A 'Download Output' button lets the user save the last output to any location.

#include <windows.h>
#include <commdlg.h>
#include <string>
#include <sstream>
#include <fstream>
#include <iostream>
#include <io.h>
#include <fcntl.h>

#include "regex_to_nfa.h"
#include "nfa_to_grammar.h"
#include "approx_match.h"
#include "xml_validator.h"
#include "rna_validator.h"
#include "diagram_generator.h"
#include <shellapi.h>

// Control IDs
enum
{
    IDC_MODE_COMBO = 1001,
    IDC_REGEX_EDIT = 1002,
    IDC_INPUT_EDIT = 1003,
    IDC_K_EDIT = 1004,
    IDC_RUN_BUTTON = 1005,
    IDC_LOAD_FILE_BUTTON = 1006,
    IDC_DOWNLOAD_BUTTON = 1007,
    IDC_SHOW_DIAGRAM_BUTTON = 1008,
    IDC_OUTPUT_EDIT = 1009
};

static std::string g_lastOutput;
static bool g_lastAccepted = false;
static HBRUSH g_hDarkBgBrush = nullptr;
static HBRUSH g_hDarkEditBrush = nullptr;
static HBRUSH g_hDarkButtonBrush = nullptr;
static HBRUSH g_hButtonHoverBrush = nullptr;
static HFONT g_hFont = nullptr;
static HFONT g_hFontBold = nullptr;

static std::string WideToUtf8(const std::wstring &w)
{
    if (w.empty())
        return {};
    int sizeNeeded = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string str(sizeNeeded, 0);
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), &str[0], sizeNeeded, nullptr, nullptr);
    return str;
}

static std::wstring Utf8ToWide(const std::string &s)
{
    if (s.empty())
        return {};
    int sizeNeeded = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0);
    std::wstring w(sizeNeeded, 0);
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), &w[0], sizeNeeded);
    return w;
}

static std::string GetWindowTextUtf8(HWND hEdit)
{
    int len = GetWindowTextLengthW(hEdit);
    std::wstring w(len, L'\0');
    if (len > 0)
    {
        GetWindowTextW(hEdit, &w[0], len + 1);
    }
    return WideToUtf8(w);
}

static std::string OpenFileDialogRead(HWND hwnd)
{
    wchar_t fileName[MAX_PATH] = L"";
    OPENFILENAMEW ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFile = fileName;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFilter = L"Text Files\0*.txt\0All Files\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_HIDEREADONLY;

    if (GetOpenFileNameW(&ofn))
    {
        std::ifstream in(fileName);
        std::ostringstream ss;
        ss << in.rdbuf();
        return ss.str();
    }
    return {};
}

static void SaveOutputToChosenFile(HWND hwnd)
{
    if (g_lastOutput.empty())
        return;

    wchar_t fileName[MAX_PATH] = L"output.txt";

    OPENFILENAMEW ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFile = fileName;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFilter = L"Text Files\0*.txt\0All Files\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.Flags = OFN_OVERWRITEPROMPT;

    if (GetSaveFileNameW(&ofn))
    {
        std::ofstream outFile(fileName, std::ios::binary);
        outFile << g_lastOutput;
    }
}

static void ShowDiagram(HWND hwnd)
{
    // Re-run the regex parsing to get the NFA structure
    // We assume the user wants the diagram for the current regex in the box
    HWND hMode = GetDlgItem(hwnd, IDC_MODE_COMBO);
    HWND hRegex = GetDlgItem(hwnd, IDC_REGEX_EDIT);
    
    int modeIndex = (int)SendMessageW(hMode, CB_GETCURSEL, 0, 0);
    // Only support diagram for the first two modes which use NFA
    if (modeIndex != 0 && modeIndex != 1) {
        MessageBoxW(hwnd, L"Diagram is only available for Regex to NFA and Approximate Matching modes.", L"Info", MB_OK | MB_ICONINFORMATION);
        return;
    }

    std::string regex = GetWindowTextUtf8(hRegex);
    if (regex.empty()) {
        MessageBoxW(hwnd, L"Please enter a regex pattern first.", L"Info", MB_OK | MB_ICONINFORMATION);
        return;
    }

    try {
        int a = 0;
        NFA nfa = createNFA(regex, a);
        
        // We must apply the same state naming logic as the text output
        // The 'convert' function performs DFS and names states S0, S1...
        // We ignore the string output here, we just want the side effect on 'nfa'
        convert(nfa); 
        
        // NOW: reorder the states physical vector to match the logical S0, S1... order
        // This ensures the diagram flows nicely (0 -> 1 -> ...)
        reorderStates(nfa);

        std::string html = generateMermaidHTML(nfa, g_lastAccepted);

        // Save to a temp file
        // We'll put it in a fixed location "diagram.html" in the current directory for simplicity
        std::string filename = "diagram.html";
        std::ofstream out(filename);
        out << html;
        out.close();

        // Open in default browser
        ShellExecuteA(NULL, "open", filename.c_str(), NULL, NULL, SW_SHOWNORMAL);
    }
    catch (...) {
         MessageBoxW(hwnd, L"Error generating diagram. Please check your regex.", L"Error", MB_OK | MB_ICONERROR);
    }
}

static void RunSelectedMode(HWND hwnd)
{
    HWND hMode = GetDlgItem(hwnd, IDC_MODE_COMBO);
    HWND hRegex = GetDlgItem(hwnd, IDC_REGEX_EDIT);
    HWND hInput = GetDlgItem(hwnd, IDC_INPUT_EDIT);
    HWND hK = GetDlgItem(hwnd, IDC_K_EDIT);

    int modeIndex = (int)SendMessageW(hMode, CB_GETCURSEL, 0, 0);
    std::string regex = GetWindowTextUtf8(hRegex);
    std::string input = GetWindowTextUtf8(hInput);

    // Remove all whitespace from regex specifically, as users often add spaces for readability
    // but the engine treats them as literal characters.
    regex.erase(std::remove_if(regex.begin(), regex.end(), ::isspace), regex.end());

    std::string out;

    try
    {
        if (modeIndex == 0) // Regex to NFA (Exact)
        {
            int a = 0;
            NFA nfa = createNFA(regex, a);
            out += convert(nfa);
            // Use Strict Match validation for Regex Mode
            out += "\nTRACE:\n" + testExactMatch(nfa, input);
            // Also write using existing logic folder
            writeOutput(out, "outputs-r");
        }
        else if (modeIndex == 1) // Approximate
        {
            int a = 0;
            NFA nfa = createNFA(regex, a);
            out += convert(nfa);

            std::string kStr = GetWindowTextUtf8(hK);
            int k = 0;
            try
            {
                if (!kStr.empty())
                    k = std::stoi(kStr);
            }
            catch (...)
            {
                k = 0;
            }

            out += "\nAPPROXIMATE\n";
            out += traceApproxMatch(nfa, input, k);
            writeOutput(out, "outputs-a");
        }
        else if (modeIndex == 2) // XML Validation
        {
            out += traceXMLValidation(input);
            writeOutput(out, "outputs-x");
        }
        else if (modeIndex == 3) // RNA Validation
        {
            out += traceRNAValidation(input);
            writeOutput(out, "outputs-p");
        }
        else
        {
            out = "Please select a mode.\n";
        }
    }
    catch (const std::exception &e)
    {
        out = std::string("Error: ") + e.what() + "\n";
    }
    catch (...)
    {
        out = "Unknown error while processing. (Possibly invalid regex.)\n";
    }

    g_lastOutput = out;
    
    // Determine if result was accepted
    g_lastAccepted = (out.find("ACCEPTED") != std::string::npos && 
                      out.find("REJECTED") == std::string::npos);

    // Free any existing console first to avoid conflicts
    FreeConsole();
    
    // Allocate a new console for this output (creates a separate console window)
    // Since we're a GUI app (-mwindows), closing this console won't terminate the app
    if (AllocConsole())
    {
        // Set console title
        SetConsoleTitleA("Automata Execution Output");
        
        // Redirect stdout and stderr to the console
        FILE* pCout;
        FILE* pCerr;
        freopen_s(&pCout, "CONOUT$", "w", stdout);
        freopen_s(&pCerr, "CONOUT$", "w", stderr);
        
        // Print output to console
        std::cout << "\n";
        std::cout << "========================================\n";
        std::cout << "EXECUTION OUTPUT\n";
        std::cout << "========================================\n";
        std::cout << out;
        std::cout << "\n========================================\n";
        std::cout << "Output complete. You can close this console window.\n";
        std::cout.flush();
        
        // Note: Since this is a GUI application (compiled with -mwindows),
        // closing the console window should not terminate the main GUI application.
        // The console is allocated separately and closing it only affects the console.
    }
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_CREATE:
    {
        // Create modern dark mode brushes
        g_hDarkBgBrush = CreateSolidBrush(RGB(25, 25, 30));           // Dark background
        g_hDarkEditBrush = CreateSolidBrush(RGB(35, 35, 40));          // Dark edit boxes
        g_hDarkButtonBrush = CreateSolidBrush(RGB(0, 120, 215));       // Modern blue button
        g_hButtonHoverBrush = CreateSolidBrush(RGB(0, 100, 180));     // Button hover

        // Create modern fonts
        g_hFont = CreateFontW(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE,
                             L"Segoe UI");
        g_hFontBold = CreateFontW(-14, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                  CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE,
                                  L"Segoe UI");

        const int margin = 20;
        const int labelWidth = 120;
        const int startX = margin + labelWidth + 10;
        int yPos = 25;

        // Mode selection
        HWND hModeLabel = CreateWindowW(L"STATIC", L"Mode:",
                      WS_VISIBLE | WS_CHILD | SS_LEFT,
                      margin, yPos, labelWidth, 24,
                      hwnd, nullptr, nullptr, nullptr);
        SendMessageW(hModeLabel, WM_SETFONT, (WPARAM)g_hFontBold, TRUE);

        HWND hMode = CreateWindowW(L"COMBOBOX", L"",
                                   WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST,
                                   startX, yPos - 2, 450, 200,
                                   hwnd, (HMENU)IDC_MODE_COMBO, nullptr, nullptr);
        SendMessageW(hMode, WM_SETFONT, (WPARAM)g_hFont, TRUE);

        SendMessageW(hMode, CB_ADDSTRING, 0, (LPARAM)L"Regex to NFA (Exact Matching)");
        SendMessageW(hMode, CB_ADDSTRING, 0, (LPARAM)L"Approximate Matching");
        SendMessageW(hMode, CB_ADDSTRING, 0, (LPARAM)L"XML Validation using PDA");
        SendMessageW(hMode, CB_ADDSTRING, 0, (LPARAM)L"RNA secondary using PDA");
        SendMessageW(hMode, CB_SETCURSEL, 0, 0);
        SendMessageW(hMode, CB_SETITEMHEIGHT, -1, 28);

        yPos += 45;

        // Regex input
        HWND hRegexLabel = CreateWindowW(L"STATIC", L"Regex Pattern:",
                      WS_VISIBLE | WS_CHILD | SS_LEFT,
                      margin, yPos, labelWidth, 24,
                      hwnd, nullptr, nullptr, nullptr);
        SendMessageW(hRegexLabel, WM_SETFONT, (WPARAM)g_hFontBold, TRUE);

        HWND hRegex = CreateWindowW(L"EDIT", L"",
                      WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL,
                      startX, yPos - 2, 450, 28,
                      hwnd, (HMENU)IDC_REGEX_EDIT, nullptr, nullptr);
        SendMessageW(hRegex, WM_SETFONT, (WPARAM)g_hFont, TRUE);

        yPos += 45;

        // Input / XML / RNA
        HWND hInputLabel = CreateWindowW(L"STATIC", L"Input / XML / RNA:",
                      WS_VISIBLE | WS_CHILD | SS_LEFT,
                      margin, yPos, labelWidth, 24,
                      hwnd, nullptr, nullptr, nullptr);
        SendMessageW(hInputLabel, WM_SETFONT, (WPARAM)g_hFontBold, TRUE);

        HWND hInput = CreateWindowW(L"EDIT", L"",
                      WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOVSCROLL | ES_MULTILINE | ES_WANTRETURN,
                      startX, yPos - 2, 450, 60,
                      hwnd, (HMENU)IDC_INPUT_EDIT, nullptr, nullptr);
        SendMessageW(hInput, WM_SETFONT, (WPARAM)g_hFont, TRUE);

        yPos += 80;

        // k (errors) input - aligned vertically
        HWND hKLabel = CreateWindowW(L"STATIC", L"k (errors):",
                      WS_VISIBLE | WS_CHILD | SS_LEFT | SS_CENTERIMAGE,
                      margin, yPos, labelWidth, 32,
                      hwnd, nullptr, nullptr, nullptr);
        SendMessageW(hKLabel, WM_SETFONT, (WPARAM)g_hFontBold, TRUE);

        HWND hK = CreateWindowW(L"EDIT", L"0",
                      WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL | ES_NUMBER,
                      startX, yPos, 80, 32,
                      hwnd, (HMENU)IDC_K_EDIT, nullptr, nullptr);
        SendMessageW(hK, WM_SETFONT, (WPARAM)g_hFont, TRUE);
        
        // Store the label handle for later use (we'll use FindWindowEx in WM_SIZE)

        // Run button
        HWND hRun = CreateWindowW(L"BUTTON", L"▶ Run",
                      WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
                      startX + 100, yPos, 120, 32,
                      hwnd, (HMENU)IDC_RUN_BUTTON, nullptr, nullptr);
        SendMessageW(hRun, WM_SETFONT, (WPARAM)g_hFontBold, TRUE);

        // Show Diagram button - placed next to Run
        HWND hDiagram = CreateWindowW(L"BUTTON", L"📊 Show Diagram",
                                       WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                                       startX + 230, yPos, 140, 32,
                                       hwnd, (HMENU)IDC_SHOW_DIAGRAM_BUTTON, nullptr, nullptr);
        SendMessageW(hDiagram, WM_SETFONT, (WPARAM)g_hFont, TRUE);
    }
    break;

    case WM_COMMAND:
    {
        int id = LOWORD(wParam);
        if (id == IDC_RUN_BUTTON)
        {
            RunSelectedMode(hwnd);
        }
        else if (id == IDC_SHOW_DIAGRAM_BUTTON)
        {
            ShowDiagram(hwnd);
        }
    }
    break;

    case WM_SIZE:
    {
        RECT rc;
        GetClientRect(hwnd, &rc);
        int w = rc.right - rc.left;
        int h = rc.bottom - rc.top;

        const int margin = 20;
        const int labelWidth = 120;
        const int startX = margin + labelWidth + 10;
        int yPos = 25;

        HWND hMode = GetDlgItem(hwnd, IDC_MODE_COMBO);
        MoveWindow(hMode, startX, yPos - 2, max(200, w - startX - margin), 28, TRUE);

        yPos += 45;
        HWND hRegex = GetDlgItem(hwnd, IDC_REGEX_EDIT);
        MoveWindow(hRegex, startX, yPos - 2, max(200, w - startX - margin), 28, TRUE);

        yPos += 45;
        HWND hInput = GetDlgItem(hwnd, IDC_INPUT_EDIT);
        // Fixed smaller height for input
        MoveWindow(hInput, startX, yPos - 2, max(200, w - startX - margin), 60, TRUE);

        yPos += 80;

        // Align k label and input field vertically
        HWND hKLabel = FindWindowExW(hwnd, nullptr, L"STATIC", L"k (errors):");
        if (hKLabel)
        {
            MoveWindow(hKLabel, margin, yPos, labelWidth, 32, TRUE);
        }
        
        HWND hK = GetDlgItem(hwnd, IDC_K_EDIT);
        MoveWindow(hK, startX, yPos, 80, 32, TRUE);

        HWND hRun = GetDlgItem(hwnd, IDC_RUN_BUTTON);
        MoveWindow(hRun, startX + 100, yPos, 120, 32, TRUE);

        HWND hDiagram = GetDlgItem(hwnd, IDC_SHOW_DIAGRAM_BUTTON);
        MoveWindow(hDiagram, startX + 230, yPos, 140, 32, TRUE);
    }
    break;

    case WM_CTLCOLORSTATIC:
    {
        HDC hdcStatic = (HDC)wParam;
        SetBkColor(hdcStatic, RGB(25, 25, 30));
        SetTextColor(hdcStatic, RGB(240, 240, 240));
        return (LRESULT)g_hDarkBgBrush;
    }

    case WM_CTLCOLOREDIT:
    {
        HDC hdc = (HDC)wParam;
        SetBkColor(hdc, RGB(35, 35, 40));
        SetTextColor(hdc, RGB(240, 240, 240));
        return (LRESULT)g_hDarkEditBrush;
    }

    case WM_CTLCOLORLISTBOX:
    {
        HDC hdc = (HDC)wParam;
        SetBkColor(hdc, RGB(35, 35, 40));
        SetTextColor(hdc, RGB(240, 240, 240));
        return (LRESULT)g_hDarkEditBrush;
    }

    case WM_CTLCOLORBTN:
    {
        HWND hBtn = (HWND)lParam;
        HDC hdc = (HDC)wParam;
        
        if (hBtn == GetDlgItem(hwnd, IDC_RUN_BUTTON))
        {
            // Primary button - blue
            SetBkColor(hdc, RGB(0, 120, 215));
            SetTextColor(hdc, RGB(255, 255, 255));
            return (LRESULT)g_hDarkButtonBrush;
        }
        else if (hBtn == GetDlgItem(hwnd, IDC_SHOW_DIAGRAM_BUTTON))
        {
             SetBkColor(hdc, RGB(0, 150, 136)); // Teal color
             SetTextColor(hdc, RGB(255, 255, 255));
             // Create a specific brush for this to clean up later or just reuse dark button brush if lazy, 
             // but let's use a temporary new brush for correctness or reuse if color matches.
             // For simplicity in this raw Win32 wrapper, let's just return a static teal brush or similar.
             // Actually, the brush returned handles the border/background fill.
             // Let's stick to the dark button brush but set text color, or create a new global brush if we want specific bg.
             // The existing code reuses g_hDarkButtonBrush for default.
             // To make it distinct, let's create a brush or just use standard dark.
             // Let's use standard dark for now to keep it simple, but set text/bk mode.
             SetBkColor(hdc, RGB(60, 60, 65)); // Same as secondary
             SetTextColor(hdc, RGB(240, 240, 240));
             return (LRESULT)g_hDarkButtonBrush;
        }
        
        SetBkColor(hdc, RGB(50, 50, 55));
        SetTextColor(hdc, RGB(240, 240, 240));
        return (LRESULT)g_hDarkButtonBrush;
    }

    case WM_ERASEBKGND:
    {
        RECT rc;
        GetClientRect(hwnd, &rc);
        FillRect((HDC)wParam, &rc, g_hDarkBgBrush);
        return 1;
    }

    case WM_DESTROY:
    {
        if (g_hDarkBgBrush) DeleteObject(g_hDarkBgBrush);
        if (g_hDarkEditBrush) DeleteObject(g_hDarkEditBrush);
        if (g_hDarkButtonBrush) DeleteObject(g_hDarkButtonBrush);
        if (g_hButtonHoverBrush) DeleteObject(g_hButtonHoverBrush);
        if (g_hFont) DeleteObject(g_hFont);
        if (g_hFontBold) DeleteObject(g_hFontBold);
        PostQuitMessage(0);
    }
    break;
    default:
        return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}

int APIENTRY wWinMain(HINSTANCE hInstance, HINSTANCE, LPWSTR, int nCmdShow)
{
    const wchar_t CLASS_NAME[] = L"AutomataGUIWindowClass";

    WNDCLASSW wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(RGB(25, 25, 30)); // Modern dark background
    wc.style = CS_HREDRAW | CS_VREDRAW;

    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(
        0,
        CLASS_NAME,
        L"Automata Group 6 | Final",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 700, 500,
        nullptr,
        nullptr,
        hInstance,
        nullptr);

    if (!hwnd)
        return 0;

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return (int)msg.wParam;
}



