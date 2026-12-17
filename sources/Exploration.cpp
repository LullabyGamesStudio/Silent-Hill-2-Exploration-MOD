#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>
#include <cmath>
#include <cstdio>
#include <cwchar>
#include <iterator>
#include <algorithm>
#include <cstdint>
#include <d3d8.h>
#include <string>
#include <vector>

// Built exclusively for the identified 32-bit SH2 1.0 image.
#define EXPLORATION_VERSION L"v2.2.2"
struct Position { float x,y,z,yaw; };
struct Place { int stage; const wchar_t* group; const wchar_t* name; const wchar_t* englishName; Position pos; };
#include "places.h"
struct Bookmark { int stage, chapter; Position pos; };
static HINSTANCE module;
static HWND game;
static WNDPROC previous;
static UINT startMessage;
static UINT_PTR timer;
static bool noclip, inMenu, f7, marked;
static Bookmark marker;
static Position flying;
static int flyingStage;
static ULONGLONG lastTick;
static std::uintptr_t base;
static wchar_t logPath[MAX_PATH]{};
static void logLine(const wchar_t* line) {
    FILE* out=nullptr;
    if (*logPath && !_wfopen_s(&out,logPath,L"a, ccs=UTF-8")) {
        fwprintf(out,L"%ls\n",line); fclose(out);
    }
}

template<class T> static T& field(std::uintptr_t imageVA) {
    return *reinterpret_cast<T*>(base + (imageVA-0x400000));
}
static bool supported(const wchar_t* path) {
    const wchar_t* name = wcsrchr(path,L'\\');
    if (!name || _wcsicmp(name+1,L"sh2pc.exe")) return false;
    FILE* f=nullptr;
    if (_wfopen_s(&f,path,L"rb")) return false;
    BCRYPT_ALG_HANDLE alg=nullptr;
    BCRYPT_HASH_HANDLE hash=nullptr;
    bool ok=BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)==0 &&
            BCryptCreateHash(alg,&hash,nullptr,0,nullptr,0,0)==0;
    unsigned char buf[16384], digest[32];
    while (ok) {
        size_t n=fread(buf,1,sizeof buf,f);
        if (!n) break;
        ok=BCryptHashData(hash,buf,static_cast<ULONG>(n),0)==0;
    }
    constexpr unsigned char expected[]={0xf3,0x1a,0x22,0x17,0x79,0xfa,0xdc,0xa4,0xda,0xe8,0xfe,0x75,0x85,0x46,0xec,0xde,0x8b,0x88,0xa8,0x8f,0xa6,0xe8,0x0f,0xad,0x7d,0xee,0x11,0x5d,0x2e,0xf6,0x20,0xe8};
    ok=ok && !ferror(f) && BCryptFinishHash(hash,digest,sizeof digest,0)==0 &&
       memcmp(digest,expected,sizeof digest)==0;
    if (hash) BCryptDestroyHash(hash);
    if (alg) BCryptCloseAlgorithmProvider(alg,0);
    fclose(f);
    return ok;
}

static int stage() { return field<unsigned char>(0x1DBBF80); }
static int chapter() { return field<unsigned char>(0x1DBC00C); }
static unsigned char* player() { return field<unsigned char*>(0x1FB7C80); }
static bool playable() {
    return field<int>(0x932174)==13 && field<int>(0x932178)==4 &&
           field<int>(0x1F7D490)==0 && !(field<unsigned>(0x932194)&0x40) &&
           field<int>(0x94CC58)==-1 && field<int>(0x1FB7DAC)>0 &&
           stage()>=2 && stage()<=58 && player()!=nullptr;
}
static Position position() {
    auto* p=player();
    Position v{};
    memcpy(&v,p+0x1c,3*sizeof(float));
    memcpy(&v.yaw,p+0x30,sizeof(float));
    return v;
}
template<class Fn> static Fn gameFunction(std::uintptr_t va) {
    return reinterpret_cast<Fn>(base+va-0x400000);
}
static bool following;
static float cameraYaw, lastEye[4];
struct FreeCamera {
    bool active = false;
    float x = 0, y = 0, z = 0, yaw = 0, pitch = 0;
};
static FreeCamera freeCamera;
static void aimCamera(float x,float y,float z,float tx,float ty,float tz) {
    lastEye[0]=x; lastEye[1]=y; lastEye[2]=z; lastEye[3]=1.f;
    float watch[4]={tx,ty,tz,1.f};
    using Aim=void(__cdecl*)(const float*,const void*,const float*,const void*,float,int);
    gameFunction<Aim>(0x51D280)(lastEye,nullptr,watch,nullptr,0.f,1);
    following=true;
}
static void releaseFlight() {
    if (following && stage()==flyingStage &&
        !memcmp(lastEye,&field<float>(0x1F8122C),3*sizeof(float))) {
        if (playable() && field<void*>(0x1F8B7B8))
            gameFunction<void(__cdecl*)(int)>(0x51D520)(1);
        else
            field<unsigned>(0x1F811E8)&=~3u;
    }
    following=false;
    noclip=false;
    freeCamera.active=false;
}
static void followPlayer(float dt) {
    if (!following && (field<unsigned>(0x1F811E8)&3u)) return;
    float turn=std::remainder(flying.yaw-cameraYaw,6.283185307f);
    cameraYaw+=turn*(1.f-std::exp(-8.f*dt));
    aimCamera(flying.x-std::sin(cameraYaw)*1550.f,flying.y-940.f,
              flying.z-std::cos(cameraYaw)*1550.f,flying.x,flying.y-520.f,flying.z);
}
static void toggleFlight() {
    if (noclip||!playable()) { releaseFlight(); return; }
    if (freeCamera.active) releaseFlight();
    noclip=true; flying=position(); flyingStage=stage(); cameraYaw=flying.yaw;
    followPlayer(0);
}
static bool key(int vk) { return (GetAsyncKeyState(vk)&0x8000)!=0; }
static void moveCamera(float dt,float forward,float right,float up,float turn,float tilt,bool fast) {
    auto& c=freeCamera;
    c.yaw=std::remainder(c.yaw+turn*1.6f*dt,6.283185307f);
    c.pitch=std::clamp(c.pitch+tilt*1.3f*dt,-1.50f,1.50f);
    const float sy=std::sin(c.yaw), cy=std::cos(c.yaw);
    const float cp=std::cos(c.pitch), sp=std::sin(c.pitch);
    const float dx=forward*sy*cp+right*cy, dy=-forward*sp-up, dz=forward*cy*cp-right*sy;
    const float step=dt*(fast?6500.f:1850.f)/std::max(1.f,std::sqrt(dx*dx+dy*dy+dz*dz));
    c.x+=dx*step; c.y+=dy*step; c.z+=dz*step;
    aimCamera(c.x,c.y,c.z,c.x+1000.f*sy*cp,c.y-1000.f*sp,c.z+1000.f*cy*cp);
}
static bool canStartFreeCamera() {
    return playable() && (following || !(field<unsigned>(0x1F811E8)&3u));
}
static void toggleFreeCamera() {
    if (freeCamera.active) { releaseFlight(); return; }
    if (!canStartFreeCamera()) return;
    Position actor=position();
    float eye[3];
    memcpy(eye,&field<float>(0x1F8123C),sizeof eye);
    if (!std::isfinite(eye[0]) || !std::isfinite(eye[1]) || !std::isfinite(eye[2])) return;
    if (noclip) releaseFlight();
    auto& c=freeCamera;
    c.x=eye[0]; c.y=eye[1]; c.z=eye[2];
    const float dx=actor.x-c.x, dz=actor.z-c.z, horizontal=std::hypot(dx,dz);
    c.yaw=horizontal>1.f?std::atan2(dx,dz):actor.yaw;
    c.pitch=std::atan2(c.y-(actor.y-520.f),std::max(1.f,horizontal));
    c.active=true; flyingStage=stage();
    moveCamera(0,0,0,0,0,0,false);
}
static bool digit(int n) { return key('0'+n) || key(VK_NUMPAD0+n); }
static void freeCameraInput(float dt) {
    moveCamera(dt,float(digit(8))-float(digit(2)),float(digit(6))-float(digit(4)),
               float(key(VK_PRIOR))-float(key(VK_NEXT)),float(digit(9))-float(digit(7)),
               float(digit(1))-float(digit(3)),key(VK_SHIFT));
}
static void advanceFlight(float dt,float dx,float dy,float dz,bool fast) {
    float length=sqrtf(dx*dx+dy*dy+dz*dz);
    if (length>0) {
        float distance=dt*(fast?10000.f:2800.f)/length;
        flying.x+=dx*distance; flying.y+=dy*distance; flying.z+=dz*distance;
        if (dx||dz) flying.yaw=atan2f(dx,dz);
    }
    // The engine compares the current and previous transform for swept collisions.
    // Place both at the virtual position, independent of the last collision response.
    auto* p=player();
    memcpy(p+0x1c,&flying,12); memcpy(p+0xcc,&flying,12);
    memcpy(p+0x30,&flying.yaw,4); memcpy(p+0xe0,&flying.yaw,4);
    memcpy(p+0xc8,&flying.y,4);
    *reinterpret_cast<float*>(p+0xb0)=0;
    field<float>(0x1FB7C98)=flying.y;
    followPlayer(dt);
}
static void fly(float dt) {
    advanceFlight(dt,float(key(VK_RIGHT))-float(key(VK_LEFT)),
                  float(key(VK_NEXT))-float(key(VK_PRIOR)),
                  float(key(VK_UP))-float(key(VK_DOWN)),key(VK_SHIFT));
}
static void travel(int target,const Position& dest) {
    if (!playable() || target<2 || target>58 || ((target>=53)!=(chapter()==1))) return;
    releaseFlight();
    const bool newStage=stage()!=target;
    // Submit a normal room connection. The stage loader creates the destination's
    // objects, camera and geometry. No story event or scripted door is executed.
    field<Position>(0x1DB9610)=dest;
    field<unsigned char>(0x1DBBF80)=static_cast<unsigned char>(target);
    auto& flags=field<unsigned>(0x932194);
    flags=(flags & ~4u) | 2u | (newStage?8u:0u);
    field<unsigned>(0x93217c)=newStage?0:4;
    for (unsigned va=0x932180;va<=0x93218c;va+=4) field<unsigned>(va)=0;
    field<unsigned>(0x932178)=1; // publish last, on the game window thread
    logLine(L"Transition demandée.");
}

static bool match(const wchar_t* hay,const wchar_t* needle) {
    return !*needle || FindNLSStringEx(LOCALE_NAME_USER_DEFAULT,
        FIND_FROMSTART|NORM_IGNORECASE|NORM_IGNORENONSPACE,hay,-1,needle,-1,nullptr,nullptr,nullptr,0)>=0;
}
#include "navigation.h"
// Some display modes deliver window messages, others need keyboard polling.
// Share the latch so one press is handled once across both paths.
struct Shortcut {
    UINT vk;
    bool held;
};
static Shortcut menuShortcut{VK_F8,false}, cameraShortcut{VK_F4,false};
static void runShortcut(const Shortcut& shortcut) {
    if (shortcut.vk==menuShortcut.vk) {
        if (inMenu) exitMenu=true; else openMenu();
    } else if (inMenu) {
        if (freeCamera.active || canStartFreeCamera()) {pending=-5; exitMenu=true;}
    } else {
        toggleFreeCamera();
    }
}
static bool pollShortcut(Shortcut& shortcut) {
    const bool down=key(shortcut.vk);
    const bool pressed=down && !shortcut.held;
    shortcut.held=down;
    return pressed;
}
static bool shortcutMessage(UINT m,WPARAM wp,LPARAM lp) {
    if ((m!=WM_KEYDOWN && m!=WM_KEYUP) || (wp!=menuShortcut.vk && wp!=cameraShortcut.vk)) return false;
    auto& shortcut=wp==menuShortcut.vk?menuShortcut:cameraShortcut;
    if (m==WM_KEYUP) {
        const bool consumed=shortcut.held;
        shortcut.held=false;
        return consumed;
    }
    if ((GetKeyState(VK_CONTROL)|GetKeyState(VK_SHIFT)|GetKeyState(VK_MENU))&0x8000) return false;
    if (!(lp&(1L<<30)) && !shortcut.held) {
        shortcut.held=true;
        runShortcut(shortcut);
    }
    return true;
}
static void tick() {
    if (inMenu) return;
#ifdef EXPLORATION_INTEGRATION_TEST
    extern void integrationTick();
    integrationTick();
#endif
    ULONGLONG now=GetTickCount64();
    float dt=std::min((now-lastTick)*0.001f,0.06f); lastTick=now;
    bool active=GetForegroundWindow()==game;
    const bool show=pollShortcut(menuShortcut), camera=pollShortcut(cameraShortcut);
    const bool unmodified=!key(VK_MENU) && !key(VK_CONTROL) && !key(VK_SHIFT);
    bool toggled=key(VK_F7), toggle=toggled&&!f7;
    f7=toggled;
    if ((noclip || freeCamera.active) && (!playable() || stage()!=flyingStage)) releaseFlight();
    if (freeCamera.active && memcmp(lastEye,&field<float>(0x1F8122C),3*sizeof(float)))
        releaseFlight();
    if (!active) return;
    if (show && unmodified) {
        runShortcut(menuShortcut);
        return;
    }
    if (camera && unmodified) runShortcut(cameraShortcut);
    else if (toggle) toggleFlight();
    if (noclip) fly(dt);
    else if (freeCamera.active) freeCameraInput(dt);
}
static LRESULT CALLBACK gameProc(HWND w,UINT m,WPARAM wp,LPARAM lp) {
    if (timer && shortcutMessage(m,wp,lp)) return 0;
    if (inMenu && menuInput(m,wp,lp)) return 0;
    if (m==startMessage) {
        timer=SetTimer(w,0x534832,15,nullptr);
        logLine(timer?L"Exploration " EXPLORATION_VERSION L" prêt. F8 : menu. F4 : caméra libre. F7 : noclip.":L"Échec du minuteur du menu.");
        return 0;
    }
    if (m==WM_TIMER && timer && wp==timer) { tick(); return 0; }
    if (m==WM_NCDESTROY && timer) { KillTimer(w,timer); timer=0; }
    return CallWindowProcA(previous,w,m,wp,lp);
}
static BOOL CALLBACK findGame(HWND w,LPARAM l) {
    DWORD pid=0; GetWindowThreadProcessId(w,&pid);
    if (pid!=GetCurrentProcessId() || GetWindow(w,GW_OWNER) || !IsWindowVisible(w)) return TRUE;
    wchar_t title[180]{}; GetWindowTextW(w,title,180);
    if (!match(title,L"Silent Hill 2") && wcscmp(title,L"SH2PC Title")) return TRUE;
    *reinterpret_cast<HWND*>(l)=w; return FALSE;
}
static DWORD WINAPI initialize(void*) {
    wchar_t path[MAX_PATH]{};
    if (!GetModuleFileNameW(nullptr,path,MAX_PATH)) return 0;
    if (GetModuleFileNameW(module,logPath,MAX_PATH)) {
        wchar_t* ext=wcsrchr(logPath,L'.');
        if (ext && wcslen(ext)==4) wcscpy_s(ext,5,L".log"); else *logPath=0;
    }
    if (!supported(path)) { logLine(L"Version de sh2pc.exe non prise en charge."); return 0; }
    english = savedEnglish();
    logLine(L"Exécutable 1.0 reconnu.");
    base=reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
    startMessage=RegisterWindowMessageW(L"SH2.Exploration.Initialise.1");
    if (!startMessage) return 0;
    for (int i=0;i<600&&!game;++i) {
        HWND found=nullptr; EnumWindows(findGame,reinterpret_cast<LPARAM>(&found));
        if (found) game=found; else Sleep(200);
    }
    if (!game) return 0;
    HMODULE pinned;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN|GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
                            reinterpret_cast<LPCWSTR>(&initialize),&pinned)) return 0;
    previous=reinterpret_cast<WNDPROC>(GetWindowLongPtrA(game,GWLP_WNDPROC));
    auto old=SetWindowLongPtrA(game,GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(gameProc));
    if (!old) return 0;
    previous=reinterpret_cast<WNDPROC>(old);
    PostMessageW(game,startMessage,0,0);
    return 0;
}
BOOL WINAPI DllMain(HINSTANCE dll,DWORD reason,void*) {
    if (reason==DLL_PROCESS_ATTACH) {
        module=dll; DisableThreadLibraryCalls(dll);
        HANDLE worker=CreateThread(nullptr,0,initialize,nullptr,0,nullptr);
        if (worker) CloseHandle(worker);
    }
    return TRUE;
}
