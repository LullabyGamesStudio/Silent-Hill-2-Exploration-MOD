#include "inventory.h"
#include "panel.h"
enum class Tab {Explore,Places,Items,Credits};
struct Row {int id; std::wstring name;};
#include "language.h"
static constexpr Translation tabs[] = {
    {L"Exploration", L"Exploration"},
    {L"Lieux", L"Locations"},
    {L"Inventaire", L"Inventory"},
    {L"Crédits", L"Credits"},
};
static constexpr int pageSize=7, rowY=148, rowH=25;
static Tab tab=Tab::Explore;
static int selected=0, first=0, zone=0, pending=0;
static std::wstring query, notice;
static std::vector<std::wstring> zones;
static std::vector<Row> rows;
static bool searchFocus=false, dirty=false, exitMenu=false;
static bool openingF8=false;
static POINT pointerPos{-1,-1};
static Panel* panel=nullptr;
static void selectRow(int i) {
    selected=std::clamp(i,0,std::max(0,int(rows.size())-1));
    first=std::clamp(first,std::max(0,selected-pageSize+1),selected);
    dirty=true;
}
static void populate() {
    first=0; rows.clear();
    if (tab==Tab::Explore) {
        rows={{-1,noclip?tr(L"Désactiver le noclip", L"Disable noclip"):tr(L"Activer le noclip", L"Enable noclip")},
              {-5,freeCamera.active?tr(L"Désactiver la caméra libre",L"Disable free camera"):tr(L"Activer la caméra libre",L"Enable free camera")},
              {-2,tr(L"Marquer ma position", L"Mark my position")},{-3,tr(L"Revenir au repère", L"Return to marker")}};
    } else if (tab==Tab::Places) {
        for (size_t i=0;i<std::size(places);++i) {
            const auto& p=places[i];
            if ((p.stage>=53)!=(chapter()==1) || (zone && zones[zone]!=p.group) ||
                (!match(p.name,query.c_str()) && !match(p.englishName,query.c_str()) &&
                 !match(p.group,query.c_str()) && !match(englishGroup(p.group),query.c_str()))) continue;
            rows.push_back({int(i),tr(p.name,p.englishName)});
        }
    } else if (tab==Tab::Items) {
        rows={{-4,tr(L"Tout recevoir d’un coup", L"Give me all items")}};
    }
    selectRow(0);
}
static void switchLanguage() {
    const int rowId = rows.empty() ? -1 : rows[selected].id;
    const int previousFirst = first;
    english = !english;
    notice.clear();
    if (!saveLanguage()) notice = tr(L"Langue modifiée pour cette session.", L"Language changed for this session.");
    populate();
    auto current = std::find_if(rows.begin(), rows.end(), [rowId](const Row& row) { return row.id == rowId; });
    if (current != rows.end()) {
        first = previousFirst;
        selectRow(int(current - rows.begin()));
    }
}
static void switchTab(Tab t) {
    tab=t; query.clear(); notice.clear(); searchFocus=false; populate();
}
static void changeZone(int step) {
    if (tab!=Tab::Places || zones.empty()) return;
    zone=(zone+step+int(zones.size()))%int(zones.size()); notice.clear(); populate();
}
static void activateRow() {
    if (rows.empty() || !playable()) return;
    int id=rows[selected].id; searchFocus=false; dirty=true;
    if (tab==Tab::Places) { pending=1+id; exitMenu=true; return; }
    if (tab==Tab::Explore) {
        if (id==-1) { pending=-1; exitMenu=true; }
        if (id==-5 && (freeCamera.active || canStartFreeCamera())) { pending=-5; exitMenu=true; }
        if (id==-2) { marker={stage(),chapter(),position()}; marked=true; notice=tr(L"Position mémorisée.", L"Position marked."); }
        if (id==-3 && marked && marker.chapter==chapter()) { pending=-3; exitMenu=true; }
        return;
    }
    toggleKit();
    notice=kitActive?tr(L"Lot reçu. Ouvre l’inventaire du jeu pour retrouver tes objets.", L"Items received. Open the game inventory to see them."):
                     tr(L"Case décochée. Les objets reçus restent dans ton inventaire.", L"Unchecked. You keep the items you received.");
}
static bool available(const Row& r) {
    return playable() && !(tab==Tab::Explore && r.id==-3 && (!marked||marker.chapter!=chapter()))
           && (r.id!=-5 || freeCamera.active || canStartFreeCamera());
}
static void box(HDC dc,int x,int y,int w,int h,COLORREF color) {
    RECT r{x,y,x+w,y+h}; SetDCBrushColor(dc,color); FillRect(dc,&r,(HBRUSH)GetStockObject(DC_BRUSH));
}
static void label(HDC dc,int x,int y,int w,int h,const std::wstring& s,int size,COLORREF color,int weight=FW_NORMAL,UINT align=DT_LEFT) {
    HFONT font=CreateFontW(-size,0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,
                           CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Segoe UI");
    auto old=SelectObject(dc,font); SetTextColor(dc,color); RECT r{x,y,x+w,y+h};
    DrawTextW(dc,s.c_str(),-1,&r,DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX|align);
    SelectObject(dc,old); DeleteObject(font);
}
static void drawPointer(HDC dc) {
    if (pointerPos.x<0 || pointerPos.y<0 || pointerPos.x>=pw || pointerPos.y>=ph) return;
    int x=pointerPos.x,y=pointerPos.y;
    POINT pts[]={{x,y},{x+1,y+14},{x+5,y+10},{x+10,y+10}};
    auto b=SelectObject(dc,GetStockObject(WHITE_BRUSH)); Polygon(dc,pts,4); SelectObject(dc,b);
}
static void paintPanel(HDC dc) {
    const COLORREF bg=RGB(25,29,30), inner=RGB(39,45,46), fg=RGB(237,236,227), muted=RGB(176,185,180);
    const COLORREF accent=RGB(182,207,168), on=RGB(28,38,28), dim=RGB(128,140,132);
    box(dc,0,0,pw,ph,RGB(95,109,102)); box(dc,1,1,pw-2,ph-2,bg);
    label(dc,22,10,430,38,L"Exploration",28,fg,FW_SEMIBOLD);
    box(dc,470,14,132,31,inner);
    label(dc,470,14,132,31,tr(L"F6 · English", L"F6 · Français"),16,fg,FW_NORMAL,DT_CENTER);
    label(dc,607,11,67,36,chapter()==1?L"Maria":L"James",16,muted,FW_NORMAL,DT_RIGHT);
    label(dc,678,11,36,36,L"×",24,fg,FW_NORMAL,DT_CENTER);
    for (int i=0;i<int(std::size(tabs));++i) {
        int x=22+i*148; label(dc,x,54,143,32,tr(tabs[i].fr, tabs[i].en),17,i==int(tab)?accent:muted,FW_SEMIBOLD,DT_CENTER);
        box(dc,x,87,143,i==int(tab)?3:1,i==int(tab)?accent:inner);
    }
    if (tab==Tab::Credits) {
        panel->logo.draw(dc);
        label(dc,22,282,680,38,tr(L"Développé par Lullaby Games Studio", L"Developed by Lullaby Games Studio"),24,fg,FW_SEMIBOLD,DT_CENTER);
        label(dc,22,323,680,29,tr(L"grâce à ChatGPT Astra", L"with the help of ChatGPT Astra"),19,accent,FW_NORMAL,DT_CENTER);
        box(dc,22,412,680,1,inner);
        label(dc,23,414,680,31,tr(L"Tab · onglet     F8 / Échap · fermer", L"Tab · next tab     F8 / Esc · close"),14,muted);
        drawPointer(dc); return;
    }
    if (tab==Tab::Explore) {
        label(dc,25,103,672,30,tr(L"Déplacement, caméra libre et repère", L"Movement, free camera and session marker"),17,muted);
    } else if (tab==Tab::Items) {
        label(dc,25,103,672,30,tr(L"Équipement et objets de progression", L"Equipment and key items"),17,muted);
    } else {
        box(dc,22,103,326,32,inner);
        label(dc,32,103,306,32,
              (searchFocus?L"⌕  ":L"")+(query.empty()?std::wstring(searchFocus?tr(L"Écris pour filtrer…", L"Type to filter…"):tr(L"Rechercher…", L"Search…")):query),
              16,query.empty()?muted:fg);
        box(dc,357,103,345,32,inner);
        label(dc,363,103,332,32,std::wstring(L"‹    ")+groupLabel(zones[zone].c_str())+L"    ›",16,fg,FW_NORMAL,DT_CENTER);
    }
    if (tab==Tab::Items) {
        box(dc,22,rowY,680,52,RGB(62,76,67));
        box(dc,37,rowY+13,26,26,available(rows[0])?accent:dim);
        box(dc,39,rowY+15,22,22,kitActive?accent:inner);
        if (kitActive) label(dc,37,rowY+11,26,29,L"✓",22,on,FW_BOLD,DT_CENTER);
        label(dc,77,rowY,454,52,rows[0].name,21,fg,FW_SEMIBOLD);
        label(dc,535,rowY,153,52,kitActive?tr(L"Activé", L"On"):tr(L"Désactivé", L"Off"),16,accent,FW_SEMIBOLD,DT_RIGHT);
        label(dc,30,208,659,29,tr(L"Armes, munitions et soins", L"Weapons, ammunition and healing items"),18,fg);
        label(dc,30,242,659,28,tr(L"Clés, objets de quête, pièces d’énigme et objets de fin", L"Keys, quest items, puzzle pieces and ending items"),18,fg);
        label(dc,30,280,659,28,tr(L"Une distribution par activation. Les objets utilisés ne sont pas recréés.", L"Check once to receive a set. Check again to restock."),15,muted);
        label(dc,30,307,659,25,std::to_wstring(heldItems())+tr(L" / 85 types d’objets en possession", L" / 85 item types held"),15,accent);
    }
    for (int i=first;tab!=Tab::Items && i<std::min(int(rows.size()),first+pageSize);++i) {
        int y=rowY+(i-first)*rowH; bool chosen=i==selected;
        if (chosen) {box(dc,22,y,680,rowH,RGB(62,76,67)); box(dc,22,y,3,rowH,accent);}
        label(dc,34,y,568,rowH,rows[i].name,16,available(rows[i])?fg:dim,chosen?FW_SEMIBOLD:FW_NORMAL);
    }
    if (rows.empty()) label(dc,34,rowY,650,32,tr(L"Aucun résultat.", L"No results."),17,muted);
    std::wstring status=notice;
    if (!playable()) status=tr(L"Reprends la partie pour utiliser ces commandes.", L"Resume gameplay to use these controls.");
    if (status.empty() && tab==Tab::Items) status=tr(L"Les objets de quête peuvent modifier ta progression.", L"Key items can affect story progression.");
    if (status.empty() && tab==Tab::Places && !rows.empty()) status=groupLabel(places[rows[selected].id].group);
    if (status.empty() && tab==Tab::Explore) status=tr(L"Flèches · se déplacer     Page ↑ / ↓ · monter / descendre     Maj · accélérer", L"Arrows · move     Page Up / Down · rise / descend     Shift · speed up");
    if (tab==Tab::Explore && !rows.empty() && rows[selected].id==-5 && playable()) {
        status=tr(L"8/2 · avancer/reculer    4/6 · pas latéral    7/9 · pivoter    1/3 · incliner",
                  L"8/2 · forward/back    4/6 · strafe    7/9 · turn    1/3 · tilt");
        label(dc,25,305,672,26,tr(L"Page ↑ / ↓ · hauteur     Maj · accélérer",L"Page Up / Down · height     Shift · speed up"),15,muted);
    }
    label(dc,25,331,672,28,status,15,muted);
    if (tab==Tab::Places) {
        label(dc,22,367,32,33,L"‹",23,fg,FW_NORMAL,DT_CENTER);
        label(dc,55,367,108,33,std::to_wstring(rows.empty()?0:selected+1)+L" / "+std::to_wstring(rows.size()),15,muted,FW_NORMAL,DT_CENTER);
        label(dc,164,367,32,33,L"›",23,fg,FW_NORMAL,DT_CENTER);
    }
    if (tab!=Tab::Items) {
        bool enabled=!rows.empty()&&available(rows[selected]);
        box(dc,430,365,272,36,enabled?accent:inner);
        std::wstring action=tab==Tab::Places?tr(L"Aller à ce lieu", L"Travel to this location"):rows[selected].name;
        label(dc,434,365,264,36,action,16,enabled?on:dim,FW_SEMIBOLD,DT_CENTER);
    }
    box(dc,22,412,680,1,inner);
    label(dc,23,414,680,31,tab==Tab::Items?tr(L"Tab · onglet     Entrée / Espace · cocher ou décocher     F8 / Échap · fermer", L"Tab · next tab     Enter / Space · toggle     F8 / Esc · close"):
          tr(L"Tab · onglet     ↑ ↓ · choisir     Entrée · valider     F8 / Échap · fermer", L"Tab · next tab     ↑ ↓ · select     Enter · confirm     F8 / Esc · close"),14,muted);
    drawPointer(dc);
}
static void clickPanel(POINT p,bool twice) {
    if (p.y>=14 && p.y<45 && p.x>=470 && p.x<602) {
        if (!twice) switchLanguage();
        return;
    }
    if (p.y>=10&&p.y<49&&p.x>=676&&p.x<716) {exitMenu=true;return;}
    if (p.y>=51&&p.y<94&&p.x>=22&&p.x<22+148*int(std::size(tabs))) {switchTab(Tab((p.x-22)/148));return;}
    if (tab==Tab::Credits) return;
    if (tab==Tab::Items) {
        if (!twice && p.y>=rowY&&p.y<rowY+52&&p.x>=22&&p.x<702) activateRow();
        return;
    }
    searchFocus=false; dirty=true;
    if (tab!=Tab::Explore && p.y>=103&&p.y<135) {
        if (p.x>=22 && p.x<(tab==Tab::Places?348:702)) searchFocus=true;
        if (tab==Tab::Places && p.x>=357 && p.x<702) changeZone(p.x<425?-1:1);
        return;
    }
    if (p.y>=rowY&&p.y<rowY+rowH*pageSize&&p.x>=22&&p.x<702) {
        int i=first+(p.y-rowY)/rowH;
        if (i<int(rows.size())) { selectRow(i); if (twice) activateRow(); }
        return;
    }
    if (p.y>=365 && p.y<=401) {
        if (p.x>=430 && p.x<702) activateRow();
        if (tab!=Tab::Explore && p.x>=22&&p.x<196) selectRow(selected+(p.x<110?-pageSize:pageSize));
    }
}
static bool menuInput(UINT m,WPARAM wp,LPARAM lp) {
    if (m==WM_KILLFOCUS || (m==WM_ACTIVATEAPP&&!wp) || m==WM_SIZE || m==WM_CLOSE ||
        m==WM_DESTROY || m==WM_DISPLAYCHANGE || m==WM_SYSKEYDOWN) {
        exitMenu=true; drop(panel->scene); drop(panel->back); return false;
    }
    if (m==WM_MOUSEMOVE || m==WM_LBUTTONDOWN || m==WM_LBUTTONDBLCLK) {
        auto p=panel->map(short(LOWORD(lp)),short(HIWORD(lp)));
        if (pointerPos.x!=p.x || pointerPos.y!=p.y) {pointerPos=p;dirty=true;}
        if (m!=WM_MOUSEMOVE) clickPanel(p,m==WM_LBUTTONDBLCLK);
        return true;
    }
    if (m==WM_MOUSEWHEEL) {selectRow(selected-short(HIWORD(wp))/WHEEL_DELTA*3);return true;}
    if (m==WM_CHAR) {
        if (tab==Tab::Places && wp>=32 && wp!=127 && query.size()<80) {
            searchFocus=true; query+=wchar_t(wp); notice.clear(); populate();
        }
        return true;
    }
    if (m==WM_KEYDOWN) {
        if ((lp&(1L<<30)) && (wp==VK_F8||wp==VK_F6||wp==VK_TAB||wp==VK_RETURN||wp==VK_SPACE)) return true;
        switch (wp) {
        case VK_F6: switchLanguage(); break;
        case VK_ESCAPE: if (!query.empty()) {query.clear();searchFocus=false;populate();} else exitMenu=true; break;
        case VK_F8: if (!openingF8) exitMenu=true; break;
        case VK_TAB: {
            constexpr int n=int(std::size(tabs));
            switchTab(Tab((int(tab)+(key(VK_SHIFT)?n-1:1))%n)); break;
        }
        case VK_UP: selectRow(selected-1); break;
        case VK_DOWN: selectRow(selected+1); break;
        case VK_PRIOR: selectRow(selected-pageSize); break;
        case VK_NEXT: selectRow(selected+pageSize); break;
        case VK_HOME: selectRow(0); break;
        case VK_END: selectRow(int(rows.size())-1); break;
        case VK_LEFT: case VK_RIGHT: changeZone(wp==VK_LEFT?-1:1); break;
        case VK_RETURN: activateRow(); break;
        case VK_SPACE: if (tab==Tab::Items) activateRow(); break;
        case VK_BACK: if (!query.empty()) {query.pop_back();notice.clear();populate();} break;
        }
        return true;
    }
    if (m==WM_KEYUP && wp==VK_F8) openingF8=false;
    return m==WM_KEYUP || (m>=WM_MOUSEFIRST&&m<=WM_MOUSELAST);
}
static void openMenu() {
    if (inMenu) return;
    Panel surface;
    if (!surface.init()) {logLine(L"Le périphérique vidéo ne permet pas l’ouverture du menu.");return;}
    zones={L"Toutes les zones"};
    for (const auto& p:places) if ((p.stage>=53)==(chapter()==1) &&
        std::find(zones.begin(),zones.end(),p.group)==zones.end()) zones.push_back(p.group);
    zone=0; pending=0; exitMenu=false; panel=&surface; inMenu=true;
    openingF8=key(VK_F8); pointerPos={-1,-1}; switchTab(tab);
    if (kitActive && heldItems()!=inventorySlots) kitActive=false;
    ULONGLONG refresh=0;
    while (!exitMenu && IsWindow(game)) {
        auto now=GetTickCount64();
        if (dirty || now>=refresh) {
            if (!surface.draw()) {logLine(L"Affichage du panneau interrompu.");break;}
            dirty=false; refresh=now+200;
        }
#ifdef EXPLORATION_INTEGRATION_TEST
        extern void integrationMenu();
        integrationMenu();
#endif
        MSG msg{};
        while (!exitMenu && PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)) {
            if (msg.message==WM_QUIT) {PostQuitMessage(int(msg.wParam));exitMenu=true;break;}
            TranslateMessage(&msg); DispatchMessageW(&msg);
        }
        if (!exitMenu) MsgWaitForMultipleObjectsEx(0,nullptr,32,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
    }
    panel=nullptr; inMenu=false; f8=key(VK_F8); f7=key(VK_F7); lastTick=GetTickCount64();
    if (pending==-1) toggleFlight();
    if (pending==-5) toggleFreeCamera();
    if (pending==-3 && marked && marker.chapter==chapter()) travel(marker.stage,marker.pos);
    if (pending>0 && size_t(pending)<=std::size(places)) {auto& p=places[pending-1];travel(p.stage,p.pos);}
}
