#include "credits.h"
constexpr int pw=724, ph=452, tw=1024, th=512;
static void paintPanel(HDC dc);
template<class T> static void drop(T*& p) { if (p) {p->Release(); p=nullptr;} }
struct Panel {
    CreditLogo logo;
    IDirect3DDevice8* dev=nullptr; // borrowed from the game
    IDirect3DSurface8 *back=nullptr,*scene=nullptr;
    IDirect3DTexture8* texture=nullptr;
    HDC dc=nullptr;
    HBITMAP image=nullptr;
    HGDIOBJ original=nullptr;
    void* pixels=nullptr;
    UINT width=0,height=0;
    float scale=1, left=0, top=0;
    bool init() {
        dev=gameFunction<IDirect3DDevice8*(__cdecl*)()>(0x4F5480)();
        if (!dev || FAILED(dev->TestCooperativeLevel()) ||
            FAILED(dev->GetBackBuffer(0,D3DBACKBUFFER_TYPE_MONO,&back))) return false;
        D3DSURFACE_DESC d{};
        if (FAILED(back->GetDesc(&d)) || !d.Width || !d.Height) return false;
        width=d.Width; height=d.Height;
        scale=std::min({(width-8.f)/pw,(height-8.f)/ph,height/660.f});
        left=(width-pw*scale)/2; top=(height-ph*scale)/2;
        if (SUCCEEDED(dev->CreateRenderTarget(width,height,d.Format,D3DMULTISAMPLE_NONE,FALSE,&scene)) &&
            FAILED(dev->CopyRects(back,nullptr,0,scene,nullptr))) drop(scene);
        if (FAILED(dev->CreateTexture(tw,th,1,0,D3DFMT_X8R8G8B8,D3DPOOL_MANAGED,&texture))) return false;
        BITMAPINFO info{}; auto& h=info.bmiHeader;
        h.biSize=sizeof h; h.biWidth=pw; h.biHeight=-ph; h.biPlanes=1; h.biBitCount=32; h.biCompression=BI_RGB;
        dc=CreateCompatibleDC(nullptr);
        image=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&pixels,nullptr,0);
        if (!dc || !image || !pixels) return false;
        original=SelectObject(dc,image); SetBkMode(dc,TRANSPARENT); return true;
    }
    ~Panel() {
        if (dc&&original) SelectObject(dc,original);
        if (image) DeleteObject(image);
        if (dc) DeleteDC(dc);
        drop(texture); drop(scene); drop(back);
    }
    POINT map(int x,int y) const {
        RECT r{}; GetClientRect(game,&r);
        return {static_cast<LONG>(std::floor((x*float(width)/std::max(1L,r.right)-left)/scale)),
                static_cast<LONG>(std::floor((y*float(height)/std::max(1L,r.bottom)-top)/scale))};
    }
    bool draw() {
        paintPanel(dc); GdiFlush();
        D3DLOCKED_RECT lock{};
        if (FAILED(texture->LockRect(0,&lock,nullptr,0))) return false;
        for (int y=0;y<ph;++y) memcpy(static_cast<char*>(lock.pBits)+y*lock.Pitch,
                                      static_cast<char*>(pixels)+4*y*pw,pw*4);
        texture->UnlockRect(0);
        DWORD state=0; D3DVIEWPORT8 viewport{};
        if (FAILED(dev->GetViewport(&viewport)) || FAILED(dev->CreateStateBlock(D3DSBT_ALL,&state))) return false;
        IDirect3DSurface8 *oldTarget=nullptr,*oldDepth=nullptr;
        IDirect3DVertexBuffer8* stream=nullptr; UINT stride=0;
        dev->GetRenderTarget(&oldTarget); dev->GetDepthStencilSurface(&oldDepth);
        dev->GetStreamSource(0,&stream,&stride);
        HRESULT result=dev->SetRenderTarget(back,nullptr);
        if (SUCCEEDED(result)) {
            D3DVIEWPORT8 full{0,0,width,height,0,1}; dev->SetViewport(&full);
            if (!scene || FAILED(dev->CopyRects(scene,nullptr,0,back,nullptr)))
                dev->Clear(0,nullptr,D3DCLEAR_TARGET,0xff121617,1,0);
            result=dev->BeginScene();
            if (SUCCEEDED(result)) {
                for (auto rs:{D3DRS_LIGHTING,D3DRS_FOGENABLE,D3DRS_ZENABLE,D3DRS_ZWRITEENABLE,
                              D3DRS_ALPHATESTENABLE,D3DRS_ALPHABLENDENABLE,D3DRS_STENCILENABLE,
                              D3DRS_CLIPPLANEENABLE}) dev->SetRenderState(rs,0);
                dev->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE);
                dev->SetRenderState(D3DRS_FILLMODE,D3DFILL_SOLID);
                dev->SetRenderState(D3DRS_COLORWRITEENABLE,15);
                dev->SetVertexShader(D3DFVF_XYZRHW|D3DFVF_TEX1); dev->SetPixelShader(0);
                dev->SetTexture(0,texture); dev->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_SELECTARG1);
                dev->SetTextureStageState(0,D3DTSS_COLORARG1,D3DTA_TEXTURE);
                dev->SetTextureStageState(0,D3DTSS_ALPHAOP,D3DTOP_SELECTARG1);
                dev->SetTextureStageState(0,D3DTSS_ALPHAARG1,D3DTA_TEXTURE);
                dev->SetTextureStageState(0,D3DTSS_TEXCOORDINDEX,0);
                dev->SetTextureStageState(0,D3DTSS_TEXTURETRANSFORMFLAGS,D3DTTFF_DISABLE);
                dev->SetTextureStageState(0,D3DTSS_MINFILTER,D3DTEXF_LINEAR);
                dev->SetTextureStageState(0,D3DTSS_MAGFILTER,D3DTEXF_LINEAR);
                dev->SetTextureStageState(0,D3DTSS_MIPFILTER,D3DTEXF_NONE);
                dev->SetTextureStageState(1,D3DTSS_COLOROP,D3DTOP_DISABLE);
                dev->SetTextureStageState(1,D3DTSS_ALPHAOP,D3DTOP_DISABLE);
                struct Vertex {float x,y,z,rhw,u,v;};
                float x=left-.5f,y=top-.5f,r=x+pw*scale,b=y+ph*scale;
                constexpr float u=float(pw)/tw,v=float(ph)/th;
                Vertex quad[]={{x,y,0,1,0,0},{r,y,0,1,u,0},{x,b,0,1,0,v},{r,b,0,1,u,v}};
                result=dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP,2,quad,sizeof(Vertex));
                HRESULT end=dev->EndScene(); if (SUCCEEDED(result)) result=end;
            }
        }
#ifdef EXPLORATION_INTEGRATION_TEST
        extern void inspectFrame(Panel&);
        if (SUCCEEDED(result)) inspectFrame(*this);
#endif
        if (oldTarget) dev->SetRenderTarget(oldTarget,oldDepth);
        dev->ApplyStateBlock(state); dev->DeleteStateBlock(state); dev->SetViewport(&viewport);
        dev->SetStreamSource(0,stream,stride); drop(stream); drop(oldTarget); drop(oldDepth);
        return SUCCEEDED(result) && SUCCEEDED(dev->Present(nullptr,nullptr,nullptr,nullptr));
    }
};
