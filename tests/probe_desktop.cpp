// Launch only the workspace test copy, on its own desktop. No keyboard input
// reaches the user's desktop. The job owns the test process and its lifetime.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
static DWORD pid;
static bool background;
static BOOL CALLBACK inspect(HWND w,LPARAM) {
    DWORD p;GetWindowThreadProcessId(w,&p);
    if (p==pid && IsWindowVisible(w)) {
        wchar_t text[150]={};GetWindowTextW(w,text,150);
        wprintf(L"Test window: %ls\n",text);
        if (background) SetWindowPos(w,HWND_BOTTOM,-6000,-6000,0,0,SWP_NOACTIVATE|SWP_NOSIZE);
        PostMessageW(w,WM_KEYDOWN,VK_RETURN,0x001c0001);
        PostMessageW(w,WM_KEYUP,VK_RETURN,0xc01c0001);
    }
    return TRUE;
}
int main(int argc,char**) {
    background=argc>1;
    HDESK desktop=background?GetThreadDesktop(GetCurrentThreadId()):CreateDesktopW(L"SH2ExplorationTest",nullptr,nullptr,0,GENERIC_ALL,nullptr);
    if (!desktop) return 2;
    HANDLE job=CreateJobObjectW(nullptr,nullptr);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim{};
    lim.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if (!job || !SetInformationJobObject(job,JobObjectExtendedLimitInformation,&lim,sizeof lim)) return 3;
    STARTUPINFOW si{};si.cb=sizeof si;wchar_t desk[]=L"SH2ExplorationTest";
    if (background) {
        si.dwFlags=STARTF_USESHOWWINDOW|STARTF_USEPOSITION;si.wShowWindow=SW_SHOWNOACTIVATE;
        si.dwX=-6000;si.dwY=-6000;
    } else si.lpDesktop=desk;
    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(L".\\sh2pc.exe",nullptr,nullptr,nullptr,FALSE,CREATE_SUSPENDED,nullptr,nullptr,&si,&pi)) return 4;
    if (!AssignProcessToJobObject(job,pi.hProcess)) { TerminateProcess(pi.hProcess,1); return 5; }
    pid=pi.dwProcessId;ResumeThread(pi.hThread);
    for (int i=0;i<68;++i) {
        if (WaitForSingleObject(pi.hProcess,1000)==WAIT_OBJECT_0) break;
        if (GetFileAttributesW(L"probe.done")!=INVALID_FILE_ATTRIBUTES) break;
        if (i%2==0) EnumDesktopWindows(desktop,inspect,0);
    }
    DWORD status;GetExitCodeProcess(pi.hProcess,&status);printf("Game status: %lu\n",status);
    CloseHandle(job);CloseHandle(pi.hProcess);CloseHandle(pi.hThread);if(!background)CloseDesktop(desktop);
}
