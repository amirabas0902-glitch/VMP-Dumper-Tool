#include <windows.h>
#include <stdio.h>
#include <tlhelp32.h>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

#define ID_BUTTON_DUMP 1
#define ID_EDIT_IP 2
#define ID_EDIT_PROCESS 3
#define ID_LISTBOX_LOG 4

HWND hEditIP, hEditProcess, hListBox;

void AddLog(const char* text) {
    SendMessage(hListBox, LB_ADDSTRING, 0, (LPARAM)text);
}

// تابع اتصال به سرور و دریافت ریسورس‌ها
void FetchAndDownloadResources(const char* serverIp) {
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        AddLog("WSAStartup failed.");
        return;
    }

    SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET) {
        AddLog("Socket creation failed.");
        WSACleanup();
        return;
    }

    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(30120); // پورت پیش‌فرض FiveM یا سرور
    inet_pton(AF_INET, serverIp, &serverAddr.sin_addr);

    AddLog("Connecting to server...");
    if (connect(sock, (SOCKADDR*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        AddLog("Connection failed. Check IP/Port.");
        closesocket(sock);
        WSACleanup();
        return;
    }

    AddLog("Connected! Requesting resource list...");
    
    // ارسال درخواست نمونه به سرور
    const char* request = "GET /resources HTTP/1.1\r\nHost: local\r\nConnection: close\r\n\r\n";
    send(sock, request, (int)strlen(request), 0);

    // دریافت پاسخ و لیست ریسورس‌ها (شبیه‌سازی ذخیره‌سازی)
    char buffer[4096];
    int bytesReceived = recv(sock, buffer, sizeof(buffer) - 1, 0);
    if (bytesReceived > 0) {
        buffer[bytesReceived] = '\0';
        AddLog("Resource list received successfully!");
        // در اینجا می‌توانید فایل‌ها را روی دیسک ذخیره کنید
        FILE* file = fopen("downloaded_resources.txt", "w");
        if (file) {
            fprintf(file, "%s", buffer);
            fclose(file);
            AddLog("Saved to downloaded_resources.txt");
        }
    } else {
        AddLog("Failed to receive data.");
    }

    closesocket(sock);
    WSACleanup();
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
    case WM_CREATE:
        CreateWindow("STATIC", "Server IP:", WS_VISIBLE | WS_CHILD, 20, 20, 80, 20, hwnd, NULL, NULL, NULL);
        hEditIP = CreateWindow("EDIT", "127.0.0.1", WS_VISIBLE | WS_CHILD | WS_BORDER, 100, 20, 150, 20, hwnd, (HMENU)ID_EDIT_IP, NULL, NULL);

        CreateWindow("STATIC", "Process:", WS_VISIBLE | WS_CHILD, 20, 50, 80, 20, hwnd, NULL, NULL, NULL);
        hEditProcess = CreateWindow("EDIT", "FiveM.exe", WS_VISIBLE | WS_CHILD | WS_BORDER, 100, 50, 150, 20, hwnd, (HMENU)ID_EDIT_PROCESS, NULL, NULL);

        CreateWindow("BUTTON", "Connect & Dump", WS_VISIBLE | WS_CHILD, 260, 20, 120, 50, hwnd, (HMENU)ID_BUTTON_DUMP, NULL, NULL);

        hListBox = CreateWindow("LISTBOX", NULL, WS_VISIBLE | WS_CHILD | WS_BORDER | WS_VSCROLL, 20, 90, 360, 150, hwnd, (HMENU)ID_LISTBOX_LOG, NULL, NULL);
        break;

    case WM_COMMAND:
        if (LOWORD(wParam) == ID_BUTTON_DUMP) {
            char ip[100];
            GetWindowText(hEditIP, ip, 100);

            AddLog("--- Starting Operation ---");
            FetchAndDownloadResources(ip);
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

    HWND hwnd = CreateWindowEx(0, CLASS_NAME, "VMP Resource Dumper", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 420, 300, NULL, NULL, hInstance, NULL);

    if (hwnd == NULL) return 0;
    ShowWindow(hwnd, nCmdShow);

    MSG msg = {};
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return 0;
}
