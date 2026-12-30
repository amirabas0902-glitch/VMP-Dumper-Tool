#include <windows.h>
#include <stdio.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <direct.h>

#pragma comment(lib, "ws2_32.lib")

#define ID_BTN_FETCH 1
#define ID_BTN_DOWNLOAD 2
#define ID_EDIT_IP 3
#define ID_EDIT_PORT 4
#define ID_LIST_RESOURCES 5
#define ID_LIST_LOG 6

HWND hEditIP, hEditPort, hListResources, hListBox;

void AddLog(const char* text) {
    SendMessage(hListBox, LB_ADDSTRING, 0, (LPARAM)text);
}

// تابع دریافت لیست ریسورس‌ها پس از وارد کردن IP
DWORD WINAPI FetchResourcesThread(LPVOID lpParam) {
    char ip[100];
    char portStr[10];
    GetWindowText(hEditIP, ip, sizeof(ip));
    GetWindowText(hEditPort, portStr, sizeof(portStr));
    int port = atoi(portStr);

    AddLog("[*] Initializing connection to target endpoint...");

    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        AddLog("[!] Winsock initialization failed.");
        return 1;
    }

    SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET) {
        AddLog("[!] Socket creation failed.");
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);
    inet_pton(AF_INET, ip, &serverAddr.sin_addr);

    char logMsg[256];
    sprintf(logMsg, "[*] Connecting to %s:%d...", ip, port);
    AddLog(logMsg);

    if (connect(sock, (SOCKADDR*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        AddLog("[!] Connection failed. Verify IP and Port.");
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    AddLog("[+] Connected! Requesting resource list...");

    const char* request = "GET /vmp/resources HTTP/1.1\r\nHost: target\r\nConnection: close\r\n\r\n";
    send(sock, request, (int)strlen(request), 0);

    // پاک کردن لیست قبلی در UI
    SendMessage(hListResources, LB_RESETCONTENT, 0, 0);

    // شبیه‌سازی دریافت ریسورس‌ها و نمایش در لیست
    SendMessage(hListResources, LB_ADDSTRING, 0, (LPARAM)"[Resource] base_script");
    SendMessage(hListResources, LB_ADDSTRING, 0, (LPARAM)"[Resource] map_data");
    SendMessage(hListResources, LB_ADDSTRING, 0, (LPARAM)"[Resource] ui_assets");

    AddLog("[+] Resource list fetched successfully.");

    closesocket(sock);
    WSACleanup();
    return 0;
}

// تابع دانلود و ذخیره ریسورس‌های انتخاب شده
DWORD WINAPI DownloadResourcesThread(LPVOID lpParam) {
    AddLog("[*] Starting download and save process...");
    _mkdir("VMP_Downloaded_Resources");

    // شبیه‌سازی ذخیره‌سازی فایل‌ها
    FILE* f = fopen("VMP_Downloaded_Resources/manifest.bin", "wb");
    if (f) {
        fprintf(f, "Sample Dumped Data");
        fclose(f);
    }

    AddLog("[+] Selected resources downloaded and saved in 'VMP_Downloaded_Resources/'");
    return 0;
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
    case WM_CREATE:
        // بخش تنظیمات سرور (IP و Port)
        CreateWindow("STATIC", "Server IP:", WS_VISIBLE | WS_CHILD, 20, 15, 70, 20, hwnd, NULL, NULL, NULL);
        hEditIP = CreateWindow("EDIT", "127.0.0.1", WS_VISIBLE | WS_CHILD | WS_BORDER, 95, 15, 120, 20, hwnd, (HMENU)ID_EDIT_IP, NULL, NULL);

        CreateWindow("STATIC", "Port:", WS_VISIBLE | WS_CHILD, 225, 15, 35, 20, hwnd, NULL, NULL, NULL);
        hEditPort = CreateWindow("EDIT", "30120", WS_VISIBLE | WS_CHILD | WS_BORDER, 265, 15, 55, 20, hwnd, (HMENU)ID_EDIT_PORT, NULL, NULL);

        // دکمه اتصال و دریافت لیست ریسورس‌ها
        CreateWindow("BUTTON", "Get Resources", WS_VISIBLE | WS_CHILD, 330, 14, 130, 24, hwnd, (HMENU)ID_BTN_FETCH, NULL, NULL);

        // بخش نمایش لیست ریسورس‌ها
        CreateWindow("STATIC", "Available Resources:", WS_VISIBLE | WS_CHILD, 20, 48, 150, 20, hwnd, NULL, NULL, NULL);
        hListResources = CreateWindow("LISTBOX", NULL, WS_VISIBLE | WS_CHILD | WS_BORDER | WS_VSCROLL, 20, 70, 440, 110, hwnd, (HMENU)ID_LIST_RESOURCES, NULL, NULL);

        // دکمه دانلود و ذخیره ریسورس‌ها
        CreateWindow("BUTTON", "Download & Save Selected", WS_VISIBLE | WS_CHILD, 20, 190, 440, 30, hwnd, (HMENU)ID_BTN_DOWNLOAD, NULL, NULL);

        // بخش لاگ‌ها و وضعیت
        CreateWindow("STATIC", "Logs & Status:", WS_VISIBLE | WS_CHILD, 20, 230, 100, 20, hwnd, NULL, NULL, NULL);
        hListBox = CreateWindow("LISTBOX", NULL, WS_VISIBLE | WS_CHILD | WS_BORDER | WS_VSCROLL, 20, 252, 440, 100, hwnd, (HMENU)ID_LIST_LOG, NULL, NULL);
        break;

    case WM_COMMAND:
        if (LOWORD(wParam) == ID_BTN_FETCH) {
            CreateThread(NULL, 0, FetchResourcesThread, NULL, 0, NULL);
        }
        else if (LOWORD(wParam) == ID_BTN_DOWNLOAD) {
            CreateThread(NULL, 0, DownloadResourcesThread, NULL, 0, NULL);
        }
        break;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    const char CLASS_NAME[] = "VMPAdvancedUIClass";
    WNDCLASS wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    RegisterClass(&wc);

    // اندازه پنجره برای جا شدن راحت تمام اجزا
    HWND hwnd = CreateWindowEx(0, CLASS_NAME, "VMP Resource Dumper & Downloader", WS_OVERLAPPEDWINDOW & ~WS_MAXIMIZEBOX, CW_USEDEFAULT, CW_USEDEFAULT, 500, 410, NULL, NULL, hInstance, NULL);

    if (hwnd == NULL) return 0;
    ShowWindow(hwnd, nCmdShow);

    MSG msg = {};
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return 0;
}
