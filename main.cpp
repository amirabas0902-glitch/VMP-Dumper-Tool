#include <windows.h>
#include <stdio.h>
#include <tlhelp32.h>
#include <string>

// تعریف شناسه‌های کنترل‌های UI
#define ID_BUTTON_DUMP 1
#define ID_EDIT_PROCESS "EDIT_PROCESS"
#define ID_LISTBOX_LOG "LISTBOX_LOG"

HWND hEditProcess, hListBox;

// تابعی برای اضافه کردن متن به لیست گزارش در UI
void AddLog(const char* text) {
    SendMessage(hListBox, LB_ADDSTRING, 0, (LPARAM)text);
}

// پیدا کردن PID (همان تابع قبلی)
DWORD GetProcessIdByName(const char* processName) {
    DWORD pid = 0;
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot != INVALID_HANDLE_VALUE) {
        PROCESSENTRY32 processEntry;
        processEntry.dwSize = sizeof(PROCESSENTRY32);
        if (Process32First(snapshot, &processEntry)) {
            do {
                if (strcmp(processEntry.szExeFile, processName) == 0) {
                    pid = processEntry.th32ProcessID;
                    break;
                }
            } while (Process32Next(snapshot, &processEntry));
        }
        CloseHandle(snapshot);
    }
    return pid;
}

// تابع مدیریت رویدادهای کلیک دکمه
LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
    case WM_CREATE:
        // ایجاد برچسب (Label)
        CreateWindow("STATIC", "Process Name:", WS_VISIBLE | WS_CHILD, 20, 20, 100, 20, hwnd, NULL, NULL, NULL);
        
        // ایجاد کادر ورودی متن
        hEditProcess = CreateWindow("EDIT", "target.exe", WS_VISIBLE | WS_CHILD | WS_BORDER, 120, 20, 150, 20, hwnd, (HMENU)ID_EDIT_PROCESS, NULL, NULL);
        
        // ایجاد دکمه Dump
        CreateWindow("BUTTON", "Start Dump", WS_VISIBLE | WS_CHILD, 280, 20, 100, 25, hwnd, (HMENU)ID_BUTTON_DUMP, NULL, NULL);

        // ایجاد لیست برای نمایش لاگ‌ها
        hListBox = CreateWindow("LISTBOX", NULL, WS_VISIBLE | WS_CHILD | WS_BORDER | WS_VSCROLL, 20, 60, 360, 150, hwnd, (HMENU)ID_LISTBOX_LOG, NULL, NULL);
        break;

    case WM_COMMAND:
        if (LOWORD(wParam) == ID_BUTTON_DUMP) {
            char processName[MAX_PATH];
            GetWindowText(hEditProcess, processName, MAX_PATH);
            
            AddLog("--- Starting Process ---");
            DWORD pid = GetProcessIdByName(processName);

            if (pid == 0) {
                AddLog("Error: Process not found!");
            } else {
                char msg[50];
                sprintf(msg, "Found PID: %lu", pid);
                AddLog(msg);

                HANDLE hProcess = OpenProcess(PROCESS_ALL_ACCESS, FALSE, pid);
                if (hProcess) {
                    AddLog("Access Granted. Dumping...");
                    // در اینجا عملیات اصلی Dump قرار می‌گیرد
                    // فعلاً فقط شبیه‌سازی می‌کنیم:
                    Sleep(1000); 
                    AddLog("Dump Completed Successfully!");
                    CloseHandle(hProcess);
                } else {
                    AddLog("Error: Failed to open process.");
                }
            }
        }
        break;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    const char CLASS_NAME[] = "DumperWindowClass";

    WNDCLASS wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    RegisterClass(&wc);

    HWND hwnd = CreateWindowEx(0, CLASS_NAME, "VMP Dumper Tool", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 420, 260, NULL, NULL, hInstance, NULL);

    if (hwnd == NULL) return 0;

    ShowWindow(hwnd, nCmdShow);

    MSG msg = {};
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return 0;
}
