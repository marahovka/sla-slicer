#include <windows.h>
#include <shellapi.h>

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
    char myPath[MAX_PATH];
    GetModuleFileNameA(NULL, myPath, MAX_PATH);
    char* lastSlash = strrchr(myPath, '\\');
    if (lastSlash) *lastSlash = 0;

    // Рабочая папка = build\apps\Backend
    char workDir[MAX_PATH];
    strcpy(workDir, myPath);
    strcat(workDir, "\\build\\apps\\Backend");

    // Путь к exe
    char exePath[MAX_PATH];
    strcpy(exePath, workDir);
    strcat(exePath, "\\Backend.exe");

    STARTUPINFO si = { sizeof(si) };
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION pi;

    CreateProcessA(NULL, exePath, NULL, NULL, FALSE,
                   CREATE_NO_WINDOW, NULL, workDir, &si, &pi);

    Sleep(2000);

    ShellExecuteA(NULL, "open", "http://localhost:8080", NULL, NULL, SW_SHOW);

    return 0;
}
