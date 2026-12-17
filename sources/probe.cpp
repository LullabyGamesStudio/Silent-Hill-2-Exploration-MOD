#define EXPLORATION_INTEGRATION_TEST
#include "Exploration.cpp"
#include <cstdarg>
static void report(const wchar_t* fmt,...) {
    wchar_t buf[512]; va_list ap;va_start(ap,fmt);vswprintf(buf,512,fmt,ap);va_end(ap);logLine(buf);
}
void inspectFrame(Panel& p) {
    static bool captured[2][4]{};
    bool& done = captured[english][static_cast<int>(tab)];
    if (done || !query.empty() || (tab==Tab::Items && !kitActive)) return;
    D3DSURFACE_DESC d{};p.back->GetDesc(&d);
    IDirect3DSurface8* img=nullptr;
    if (FAILED(p.dev->CreateImageSurface(p.width,p.height,d.Format,&img))) return;
    HRESULT hr=p.dev->CopyRects(p.back,nullptr,0,img,nullptr);
    D3DLOCKED_RECT l{};
    if (SUCCEEDED(hr) && SUCCEEDED(img->LockRect(&l,nullptr,D3DLOCK_READONLY))) {
        int x=static_cast<int>(p.left+(tab==Tab::Items?43:456)*p.scale),y=static_cast<int>(p.top+(tab==Tab::Items?167:374)*p.scale);
        unsigned pix=*(unsigned*)((char*)l.pBits+y*l.Pitch+x*4);
        report(L"CHECK FRAME %d pixel=%06x format=%u size=%ux%u scene=%d",static_cast<int>(tab),pix&0xffffff,d.Format,p.width,p.height,p.scene!=nullptr);
        char path[40];snprintf(path,sizeof path,"probe-v222-%s-%d.bmp",english ? "en" : "fr",static_cast<int>(tab));
        if (d.Format==D3DFMT_X8R8G8B8 || d.Format==D3DFMT_A8R8G8B8) {
            FILE* f=fopen(path,"wb"); if(f) {
                BITMAPINFOHEADER h{}; h.biSize=sizeof h;h.biWidth=p.width;h.biHeight=-int(p.height);
                h.biPlanes=1;h.biBitCount=32;BITMAPFILEHEADER fh{};
                fh.bfType=0x4d42;fh.bfOffBits=sizeof fh+sizeof h;fh.bfSize=fh.bfOffBits+4*p.width*p.height;
                fwrite(&fh,1,sizeof fh,f);fwrite(&h,1,sizeof h,f);
                for(UINT i=0;i<p.height;++i)fwrite((char*)l.pBits+i*l.Pitch,4,p.width,f);
                fclose(f); done=true;
            }
        }
        img->UnlockRect();
    } else { report(L"CHECK FRAME readback=%08x",unsigned(hr)); }
    img->Release();
}
static void press(UINT k){PostMessageW(game,WM_KEYDOWN,k,1);PostMessageW(game,WM_KEYUP,k,1);}
// Exercise the mod's window procedure without sending keyboard input to the user's desktop.
static void pressFunctionKey(UINT vk,bool repeat=false) {
    BYTE saved[256]{}, keys[256]{};
    GetKeyboardState(saved); memcpy(keys,saved,sizeof keys);
    keys[VK_CONTROL]=keys[VK_SHIFT]=keys[VK_MENU]=0;
    SetKeyboardState(keys);
    SendMessageW(game,WM_KEYDOWN,vk,1);
    if (repeat) SendMessageW(game,WM_KEYDOWN,vk,(1L<<30)|1);
    SendMessageW(game,WM_KEYUP,vk,(1L<<30)|1);
    SetKeyboardState(saved);
}
static int visit=0, step=0;
void integrationMenu(){
    if (visit==1) {
        static int placeId = -1;
        switch (step++) {
        case 0: SendMessageW(game,WM_KEYUP,VK_F8,1); press(VK_F6); break;
        case 1:
            report(L"CHECK English menu=%d saved=%d",english,savedEnglish());
            press(VK_TAB); break;
        case 2:
            clickPanel({500,30},false); break;
        case 3:
            switchTab(Tab::Places);
            query=L"motorhome"; populate();
            placeId = rows.empty() ? -1 : rows[selected].id;
            report(L"CHECK FR search by English name: %ls", rows.empty()?L"MISSING":rows[selected].name.c_str());
            press(VK_F6); break;
        case 4:
            report(L"CHECK EN preserves search and location=%d", query==L"motorhome" && !rows.empty() && rows[selected].id==placeId);
            query=L"belvedere"; populate();
            report(L"CHECK EN search by French name: %ls",rows.empty()?L"MISSING":rows[selected].name.c_str());
            press(VK_TAB); break;
        case 5: press(VK_SPACE); break;
        case 6:
            press(VK_F6); break;
        case 7:
            report(L"CHECK FR kit=%d held=%d",kitActive,heldItems());
            press(VK_SPACE); break;
        case 8: press(VK_TAB); break;
        case 9: clickPanel({500,30},false); break;
        case 10:
            report(L"CHECK EN credits=%d saved=%d",tab==Tab::Credits && english,savedEnglish());
            pressFunctionKey(VK_F8); break;
        }
    } else if (visit==2) {
        if (!step) {switchTab(Tab::Places);for(wchar_t c:std::wstring(L"312"))PostMessageW(game,WM_CHAR,c,1);++step;}
        else {report(L"CHECK selected %ls",rows.empty()?L"(none)":rows[selected].name.c_str());press(VK_RETURN);}
    } else if (visit==3) {
        if (step++==0) { switchTab(Tab::Explore); press(VK_DOWN); }
        else { press(VK_RETURN); }
    }
}
void integrationTick() {
    static int phase=0,ticks=0; static float firstX=0;static ULONGLONG start=0;
    if (phase==8) {
        int event=field<int>(0x932178);
        if (event==6) {
            report(L"CHECK native inventory opened, 85 slots held=%d",heldItems());
            press(VK_ESCAPE);phase=9;return;
        }
        if (GetTickCount64()-start>2000) phase=1;
        else return;
    }
    if (phase==9) {
        if (field<int>(0x932178)==6) {press(VK_ESCAPE);return;}
        phase=1;
    }
    if (!playable()) return;
    if (!phase) {
        report(L"CHECK startup language=%ls",english?L"en":L"fr");
        english=false; logLine(L"CHECK v2.2.2 game playable");
        report(L"CHECK Alt+F4 passed through=%d",!shortcutMessage(WM_SYSKEYDOWN,VK_F4,1));
        report(L"CHECK old letters passed through=%d",!shortcutMessage(WM_KEYDOWN,'C',1) && !shortcutMessage(WM_KEYDOWN,'M',1));
        if (canStartFreeCamera()) {
            pressFunctionKey(VK_F4,true);
            report(L"CHECK F4 in starting area=%d",freeCamera.active && !inMenu);
            pressFunctionKey(VK_F4);
        }
        visit=1;step=0;phase=8;pressFunctionKey(VK_F8);
        report(L"CHECK menu shortcut opened and closed=%d",step==11 && !inMenu);
        press('I'); start=GetTickCount64();return;
    }
    if (phase==1) {visit=2;step=0;openMenu();phase=2;return;}
    if (phase==2 && stage()==42 && field<int>(0x1fb7dac)==162) {
        report(L"CHECK room312 flags=%x",field<unsigned>(0x1F811E8));
        toggleFlight();phase=3;start=GetTickCount64();return;
    }
    if (phase==3 && GetTickCount64()-start<3000) {
        advanceFlight(.016f,-1,0,0,false);
        float actual=field<float>(0x1F8123C);
        if (++ticks==15) firstX=actual;
        if (ticks%15==0) report(L"CHECK fly player=%.1f eye=%.1f target=%.1f flags=%x",position().x,actual,lastEye[0],field<unsigned>(0x1F811E8));
        return;
    }
    if (phase==3) {
        report(L"CHECK camera displacement %.1f",field<float>(0x1F8123C)-firstX);
        toggleFlight();report(L"CHECK camera released flags=%x",field<unsigned>(0x1F811E8));phase=4;return;
    }
    static Position actorBefore;
    static float eyeBefore[3], previousYaw, previousPitch;
    if (phase==4) {
        pressFunctionKey(VK_F4,true);
        if (!freeCamera.active || inMenu) { logLine(L"FAIL direct free camera shortcut");phase=12;return; }
        actorBefore=position(); memcpy(eyeBefore,&field<float>(0x1F8123C),sizeof eyeBefore);
        previousYaw=freeCamera.yaw; previousPitch=freeCamera.pitch;
        start=GetTickCount64();phase=5;return;
    }
    if (phase==5 && GetTickCount64()-start<1800) {
        moveCamera(.016f,1,.4f,.3f,.6f,.2f,false);return;
    }
    if (phase==5) {
        auto now=position();
        const float delta=std::hypot(now.x-actorBefore.x,now.z-actorBefore.z);
        float eyeDelta=std::hypot(field<float>(0x1F8123C)-eyeBefore[0],field<float>(0x1F81244)-eyeBefore[2]);
        report(L"CHECK free camera active=%d playerDelta=%.2f eyeDelta=%.2f yawDelta=%.2f pitchDelta=%.2f",
               freeCamera.active,delta,eyeDelta,freeCamera.yaw-previousYaw,freeCamera.pitch-previousPitch);
        pressFunctionKey(VK_F4,true);
        report(L"CHECK free camera off=%d nativeFlags=%x",!freeCamera.active,field<unsigned>(0x1F811E8));
        visit=3;step=0;openMenu();report(L"CHECK menu camera command=%d",freeCamera.active);
        pressFunctionKey(VK_F4);
        toggleFlight();toggleFreeCamera();
        report(L"CHECK noclip to free camera=%d",freeCamera.active && !noclip);
        toggleFlight();report(L"CHECK free camera to noclip=%d",!freeCamera.active && noclip);
        releaseFlight();phase=12;
    }
    if (phase==12) {FILE*f=fopen("probe.done","w");if(f)fclose(f);phase=13;}
}
