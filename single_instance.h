#pragma once
namespace singleInstance {
// Kernel handles are shared by all copies in this Windows session, regardless of EXE path.
struct Guard {
    HANDLE mutex=nullptr,event=nullptr;bool owner=false;const wchar_t*property=nullptr;
    Guard()=default;Guard(const Guard&)=delete;Guard&operator=(const Guard&)=delete;
    ~Guard(){if(owner)ReleaseMutex(mutex);if(mutex)CloseHandle(mutex);if(event)CloseHandle(event);}
    static BOOL CALLBACK allowForeground(HWND window,LPARAM parameter){auto name=reinterpret_cast<const wchar_t*>(parameter);if(GetPropW(window,name)){DWORD pid=0;GetWindowThreadProcessId(window,&pid);if(pid)AllowSetForegroundWindow(pid);return FALSE;}return TRUE;}
    // 1 = owner, 0 = request delivered to owner, -1 = kernel object failure.
    int acquire(bool test){
        property=test?L"LumaChat.Instance.Test.Owner":L"LumaChat.Instance.Owner";
        event=CreateEventW(nullptr,FALSE,FALSE,test?L"Local\\LumaChat.Instance.Test.Activate.v1":L"Local\\LumaChat.Instance.Activate.v1");
        if(!event)return -1;
        mutex=CreateMutexW(nullptr,TRUE,test?L"Local\\LumaChat.Instance.Test.Lock.v1":L"Local\\LumaChat.Instance.Lock.v1");
        if(!mutex)return -1;
        DWORD error=GetLastError();if(error!=ERROR_ALREADY_EXISTS){owner=true;return 1;}
        DWORD wait=WaitForSingleObject(mutex,0);
        if(wait==WAIT_OBJECT_0||wait==WAIT_ABANDONED){owner=true;return 1;}
        if(wait!=WAIT_TIMEOUT)return -1;
        EnumWindows(allowForeground,reinterpret_cast<LPARAM>(property));
        return SetEvent(event)?0:-1;
    }
    bool requested()const{return owner&&WaitForSingleObject(event,0)==WAIT_OBJECT_0;}
};
static Guard guard;
static bool testMode=false;
static unsigned testTicks=0;
}
