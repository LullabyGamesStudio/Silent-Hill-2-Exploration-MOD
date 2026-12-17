#include <objidl.h>
#include <gdiplus.h>
#include <shlwapi.h>
#include <memory>

class CreditLogo {
    ULONG_PTR token=0;
    IStream* stream=nullptr;
    std::unique_ptr<Gdiplus::Bitmap> bitmap;
    bool attempted=false;
    void load() {
        attempted=true;
        auto res=FindResourceW(module,MAKEINTRESOURCEW(201),MAKEINTRESOURCEW(10));
        if (!res) return;
        const auto* data=static_cast<const BYTE*>(LockResource(LoadResource(module,res)));
        Gdiplus::GdiplusStartupInput input;
        if (!data || Gdiplus::GdiplusStartup(&token,&input,nullptr)!=Gdiplus::Ok) return;
        stream=SHCreateMemStream(data,SizeofResource(module,res));
        if (stream) bitmap.reset(Gdiplus::Bitmap::FromStream(stream));
    }
public:
    void draw(HDC dc) {
        if (!attempted) load();
        if (!bitmap || bitmap->GetLastStatus()!=Gdiplus::Ok) return;
        Gdiplus::Graphics g(dc);
        g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        // Fit the painted area of the original transparent PNG.
        g.DrawImage(bitmap.get(),Gdiplus::Rect(155,132,414,128),328,207,794,248,Gdiplus::UnitPixel);
    }
    ~CreditLogo() {
        bitmap.reset();
        if (stream) stream->Release();
        if (token) Gdiplus::GdiplusShutdown(token);
    }
};
