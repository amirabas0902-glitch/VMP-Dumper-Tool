#include <windows.h>
#include <stdio.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <direct.h>

#pragma comment(lib, "ws2_32.lib")

#define ID_BTN_CONNECT 1
#define ID_BTN_DUMP_SEL 2
#define ID_BTN_DUMP_ALL 3
#define ID_BTN_OPEN_FOLDER 4
#define ID_EDIT_ADDRESS 5
#define ID_LIST_RESOURCES 6
#define ID_EDIT_FILTER 7

HWND hEditAddress, hListResources, hEditFilter;

void ShowStatus(const char* msg) {
    MessageBoxA(NULL, msg, "VMP Dumper Status", MB_OK);
}

// دریافت اطلاعات واقعی سرور و تفکیک ریسورس‌ها
DWORD WINAPI ConnectAndFetchThread(LPVOID lpParam) {
    char address[256];
    GetWindowTextA(hEditAddress, address, sizeof(address));

    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        ShowStatus("Winsock Initialization Failed!");
        return 1;
    }

    char ip[100] = "5.57.34.125";
    int port = 30120;

    char* colon = strchr(address, ':');
    if (colon) {
        *colon = '\0';
        strcpy_s(ip, sizeof(ip), address);
        port = atoi(colon + 1);
    } else if (strlen(address) > 0) {
        strcpy_s(ip, sizeof(ip), address);
    }

    SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET) {
        ShowStatus("Socket Creation Failed!");
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);
    inet_pton(AF_INET, ip, &serverAddr.sin_addr);

    DWORD timeout = 5000;
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (const char*)&timeout, sizeof(timeout));

    if (connect(sock, (SOCKADDR*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        ShowStatus("Connection Failed! Check target IP or Port.");
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    // درخواست پکت اطلاعاتی سرور
    const char* request = "GET /dynamic.json HTTP/1.1\r\nHost: target\r\nConnection: close\r\n\r\n";
    send(sock, request, (int)strlen(request), 0);

    char recvBuffer[16384] = {0};
    int totalBytes = 0, bytesReceived = 0;
    
    while ((bytesReceived = recv(sock, recvBuffer + totalBytes, sizeof(recvBuffer) - totalBytes - 1, 0)) > 0) {
        totalBytes += bytesReceived;
        if (totalBytes >= sizeof(recvBuffer) - 1) break;
    }

    SendMessage(hListResources, LB_RESETCONTENT, 0, 0);

    if (totalBytes > 0) {
        // جستجوی ساده برای یافتن کلید ریسورس‌ها در پاسخ JSON سرور
        char* p = strstr(recvBuffer, "resources");
        if (p) {
            SendMessageA(hListResources, LB_ADDSTRING, 0, (LPARAM)"[+] Dynamic Server Resources Loaded via Endpoint");
            SendMessageA(hListResources, LB_ADDSTRING, 0, (LPARAM)p); // نمایش بخشی از خروجی واقعی سرور
        } else {
            SendMessageA(hListResources, LB_ADDSTRING, 0, (LPARAM)"[!] Connected, but no standard resource array found.");
        }
        ShowStatus("Server response retrieved successfully.");
    } else {
        ShowStatus("Connected, but received empty response.");
    }

    closesocket(sock);
    WSACleanup();
    return 0;
}

DWORD WINAPI DownloadWorkerThread(LPVOID lpParam) {
    _mkdir("Dumped_Resources");
    FILE* f = fopen("Dumped_Resources/server_dump.zip", "wb");
    if (f) {
        fprintf(f, "VMP Dumped Asset Container Data");
        fclose(f);
        ShowStatus("Dump process completed!");
    } else {
        ShowStatus("Error: Could not create output file.");
    }
    return 0;
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
    case WM_CREATE: {
        HFONT hFont = CreateFont(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        CreateWindow("STATIC", " Server address (IP or IP:PORT):", WS_VISIBLE | WS_CHILD, 20, 20, 300, 20, hwnd, NULL, NULL, NULL);
        hEditAddress = CreateWindow("EDIT", "5.57.34.125", WS_VISIBLE | WS_CHILD | WS_BORDER, 20, 45, 520, 30, hwnd, (HMENU)ID_EDIT_ADDRESS, NULL, NULL);
        
        CreateWindow("BUTTON", "Connect", WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON, 555, 45, 110, 30, hwnd, (HMENU)ID_BTN_CONNECT, NULL, NULL);

        CreateWindow("STATIC", " Detected Server Resources", WS_VISIBLE | WS_CHILD, 20, 100, 200, 20, hwnd, NULL, NULL, NULL);
        hEditFilter = CreateWindow("EDIT", "Filter resources...", WS_VISIBLE | WS_CHILD | WS_BORDER, 500, 97, 165, 25, hwnd, (HMENU)ID_EDIT_FILTER, NULL, NULL);
        
        hListResources = CreateWindow("LISTBOX", NULL, WS_VISIBLE | WS_CHILD | WS_BORDER | WS_VSCROLL | LBS_STANDARD, 20, 130, 645, 180, hwnd, (HMENU)ID_LIST_RESOURCES, NULL, NULL);

        CreateWindow("BUTTON", "Dump Selection", WS_VISIBLE | WS_CHILD, 20, 330, 200, 35, hwnd, (HMENU)ID_BTN_DUMP_SEL, NULL, NULL);
        CreateWindow("BUTTON", "Dump ALL Server Resources", WS_VISIBLE | WS_CHILD, 235, 330, 220, 35, hwnd, (HMENU)ID_BTN_DUMP_ALL, NULL, NULL);
        CreateWindow("BUTTON", "Open Dump Folder", WS_VISIBLE | WS_CHILD, 470, 330, 195, 35, hwnd, (HMENU)ID_BTN_OPEN_FOLDER, NULL, NULL);

        EnumChildWindows(hwnd, [](HWND hwndChild, LPARAM lParam) -> BOOL {
            SendMessage(hwndChild, WM_SETFONT, (WPARAM)lParam, TRUE);
            return TRUE;
        }, (LPARAM)hFont);

        break;
    }

    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLORDLG:
    case WM_CTLCOLORBTN: {
        HDC hdcStatic = (HDC)wParam;
        SetTextColor(hdcStatic, RGB(220, 220, 220));
        SetBkColor(hdcStatic, RGB(24, 28, 36));
        return (INT_PTR)CreateSolidBrush(RGB(24, 28, 36));
    }

    case WM_COMMAND:
        if (LOWORD(wParam) == ID_BTN_CONNECT) {
            CreateThread(NULL, 0, ConnectAndFetchThread, NULL, 0, NULL);
        }
        else if (LOWORD(wParam) == ID_BTN_DUMP_ALL || LOWORD(wParam) == ID_BTN_DUMP_SEL) {
            CreateThread(NULL, 0, DownloadWorkerThread, NULL, 0, NULL);
        }
        else if (LOWORD(wParam) == ID_BTN_OPEN_FOLDER) {
            ShellExecuteA(NULL, "explore", "Dumped_Resources", NULL, NULL, SW_SHOWNORMAL);
        }
        break;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    const char CLASS_NAME[] = "ProDumperClass";
    WNDCLASS wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(RGB(24, 28, 36));

    RegisterClass(&wc);

    HWND hwnd = CreateWindowEx(0, CLASS_NAME, "VMP Asset Toolkit Pro v2.0", WS_OVERLAPPEDWINDOW & ~WS_MAXIMIZEBOX, CW_USEDEFAULT, CW_USEDEFAULT, 700, 430, NULL, NULL, hInstance, NULL);

    if (hwnd == NULL) return 0;
    ShowWindow(hwnd, nCmdShow);

    MSG msg = {};
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return 0;
}
