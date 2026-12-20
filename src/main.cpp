// Proceso residente: carga la DLL en Explorer y duerme hasta que Explorer se reinicie.
// No usa la runtime de C para ocupar lo minimo posible.
#include <windows.h>

static bool Inject(HWND taskbar, DWORD threadId)
{
    HMODULE dll = LoadLibraryW(L"better-taskbar.dll");
    if (!dll) return false;

    bool ok = false;
    if (auto proc = reinterpret_cast<HOOKPROC>(GetProcAddress(dll, "HookProc")))
    {
        if (HHOOK hook = SetWindowsHookExW(WH_CALLWNDPROC, proc, dll, threadId))
        {
            // Este mensaje hace que Explorer cargue la DLL y ejecute HookProc.
            DWORD_PTR result;
            ok = SendMessageTimeoutW(taskbar, WM_NULL, 0, 0, SMTO_NORMAL, 10000, &result) != 0;
            UnhookWindowsHookEx(hook);
        }
    }
    FreeLibrary(dll);
    return ok;
}

extern "C" void Start()
{
    CreateMutexW(nullptr, FALSE, L"Local\\better-taskbar");
    if (GetLastError() == ERROR_ALREADY_EXISTS) ExitProcess(0);

    for (;;)
    {
        DWORD pid = 0;
        HWND taskbar = FindWindowW(L"Shell_TrayWnd", nullptr);
        DWORD threadId = taskbar ? GetWindowThreadProcessId(taskbar, &pid) : 0;
        HANDLE explorer = pid ? OpenProcess(SYNCHRONIZE, FALSE, pid) : nullptr;

        if (explorer)
        {
            if (Inject(taskbar, threadId))
                WaitForSingleObject(explorer, INFINITE); // 0 % de CPU
            CloseHandle(explorer);
        }
        Sleep(1000); // Explorer aun no esta listo: reintentar
    }
}
