#include "headers/widgets.hpp"
#include "data/oni.hpp"
#include <numeric>
#include <string>

// The window of Aster (frame 5460): 616 x 694 with the tab row (50 high) over the sidebar (198 wide) and the panel of
// cards. The sidebar and the tabs can be dragged to the other side, into a strip beside the window or (the tabs) back
// to the top; the window itself is resized at its edges and the cards are reordered by drag and drop. A theme of the
// Appearance popup uncovers itself in a circle that grows from the middle of the window. Measurements in NACHBAU.md.
namespace aster {
namespace {
constexpr float radius=16,topH=50,navW=198,navStripIn=56,barStripIn=48,gap=6;
// the strips beside the window (frame 2600): the sidebar 57 x 358.5 seven from the window, the tabs 50 x 331.5 six
// from it, both centred on the window; the tab row adds 47 to the height of the window (frames 2600 and 5460)
constexpr float navStripOut=57,barStripOut=50,navGap=7,barGap=6,navStripH=358.5f,barStripH=331.5f,rowGrowth=47;
constexpr float sideGap=4;              // a side panel of the sidebar (frames 1268-1800)
constexpr float minW=560,minH=480;

Box Glide(Box shown,Box goal,float dt){
    // a part that appears or goes away does so at once; one that stays glides to its new place
    if(shown.w<=0||goal.w<=0)return goal;
    return {approach(shown.x,goal.x,motion::glide,dt),approach(shown.y,goal.y,motion::glide,dt),
        approach(shown.w,goal.w,motion::glide,dt),approach(shown.h,goal.h,motion::glide,dt)};
}

// where everything sits for this state (the pointer opens a strip of the sidebar to its full width)
Layout Arrange(const State& s,ImVec2 pointer,const Box& shownNav){
    Layout l;
    const Box w{s.window.x,s.window.y,s.size.x,s.size.y};
    l.win=w;
    const auto& nav=s.nav;
    const auto& bar=s.bar;
    float left=w.x,right=w.Right(),top=w.y;
    // the tab row spans the window, the columns stand below it (frames 1180, 2400)
    if(bar.dock==Top){l.top={w.x,w.y,w.w,topH};top+=topH;}
    if(bar.dock==InLeft){l.bar={left,top,barStripIn,w.Bottom()-top};left+=barStripIn;}
    if(bar.dock==InRight){l.bar={right-barStripIn,top,barStripIn,w.Bottom()-top};right-=barStripIn;}
    const float navIn=nav.compact?navStripIn:navW;
    if(nav.dock==InLeft){l.nav={left,top,navIn,w.Bottom()-top};left+=navIn;}
    if(nav.dock==InRight){l.nav={right-navIn,top,navIn,w.Bottom()-top};right-=navIn;}
    // lifted out of its column it leaves the place empty while the drop would put it back there (frames 214-247,
    // 8224-8272); held outside the window the cards take the place at once (frame 1240)
    if(nav.dock==Held&&nav.keep&&nav.was==InLeft)left+=navIn;
    if(nav.dock==Held&&nav.keep&&nav.was==InRight)right-=navIn;
    // the strips and the open sidebar beside the window stand in the middle of the window without what the tab row
    // added on top (frames 330, 1850, 2806, 8400, 8800: 505, 518.5, 518.5, 505, 480, each 324 above the foot)
    const float middle=s.grown?(w.y+rowGrowth+w.Bottom())/2:w.y+w.h/2;
    const bool navOut=nav.dock==OutLeft||nav.dock==OutRight;
    if(navOut&&nav.tall){
        // a side panel: as tall as the window, close beside it, 198 wide or a strip of 56 (its edge sets which)
        const float nw=nav.compact?navStripIn:navW;
        l.nav={nav.dock==OutLeft?w.x-sideGap-nw:w.Right()+sideGap,w.y,nw,w.h};
    }else if(navOut&&nav.compact)l.nav={nav.dock==OutLeft?w.x-navGap-navStripOut:w.Right()+navGap,middle-navStripH/2,navStripOut,navStripH};
    // open beside the window: a panel of its own as tall as its rows (frames 2760, 8300: 516 with three pinned
    // switches, 26.5 more for each further one) or as the user dragged its edge
    const float openH=nav.outH>0?nav.outH:436.5f+26.5f*float(s.pinned.size());
    // it touches the window (frame 8300: 460 to 658 beside the window at 657.3)
    if(navOut&&!nav.tall&&!nav.compact)l.nav={nav.dock==OutLeft?w.x-navW:w.Right(),middle-openH/2,navW,openH};
    if(bar.dock==OutLeft)l.bar={w.x-barGap-barStripOut,middle-barStripH/2,barStripOut,barStripH};
    if(bar.dock==OutRight)l.bar={w.Right()+barGap,middle-barStripH/2,barStripOut,barStripH};
    l.cards={left,top,right-left,w.Bottom()-top};
    l.navFull=!nav.compact;
    // a strip of the sidebar opens under the pointer (live; the replay opens it where the recording does): outside the
    // window as a panel of its own, inside over the cards
    if(!l.navFull&&nav.dock!=Held&&shownNav.Has(pointer)){
        l.navFull=true;
        if(navOut&&nav.tall)l.nav={nav.dock==OutLeft?w.x-sideGap-navW:w.Right()+sideGap,w.y,navW,w.h};
        else if(nav.dock==OutLeft)l.nav={w.x-navW,middle-openH/2,navW,openH};
        else if(nav.dock==OutRight)l.nav={w.Right(),middle-openH/2,navW,openH};
        else if(nav.dock==InLeft)l.nav={l.nav.x,l.nav.y,navW,l.nav.h};
        else if(nav.dock==InRight)l.nav={l.nav.Right()-navW,l.nav.y,navW,l.nav.h};
    }
    return l;
}

// the card a pinned switch belongs to: Buy Presets (Player > Inventory), Motion Preview, Smooth Aimbot and Aim Guide
// (Combat > Smooth Aimbot); Movement Speed lies on no page that opens
ImGuiID PinId(int which){
    static constexpr int page[pinnedTotal]{Player*3+1,Combat*3+1,Combat*3+1,Combat*3+1,-1},index[pinnedTotal]{0,4,7,15,0};
    which=std::clamp(which,0,pinnedTotal-1);
    return page[which]<0?ImHashStr("movement speed"):CardId(page[which],index[which]);
}

// the tab row: the user pill at the left, the tabs in the middle, four buttons at the right (frame 5460)
// the tab row as icons only, right after the tabs dock on top (frames 1060-1157): the user ring at the left, the tab
// icons around the middle 35.5 apart with the chosen one in a disc, the four buttons where the full row has them
void DrawTopIcons(const Canvas& c,Menu& m,Box b,bool& favorites){
    const auto& p=c.Pal();
    auto& s=m.state;
    const float y=b.y+23;
    c.Disc(b.x+22,y,15.5f,p.lyapos);
    c.Ring(b.x+22,y,15.5f,alpha(p.lyaposEdge,.25f),1.2f);
    {
        auto& d=*c.dl;
        d.PathClear();
        d.PathArcTo(c.P(b.x+22,y),15*c.z,-IM_PI/2,IM_PI*.85f,28);
        d.PathStroke(c.C(p.lyaposEdge),0,1.6f*c.z);
    }
    oni_profile::draw(c.dl,c.P(b.x+9,y-13),26*c.z,c.C(white));
    const auto& sec=Sections(s.category);
    const int chosen=s.tab[s.category];
    for(int i=0;i<sec.tabCount;i++){
        const float x=b.x+b.w/2+35.5f*float(i-chosen);
        if(i==chosen){c.Disc(x,y,15.5f,p.tabPick);c.Ring(x,y,15.5f,p.tabPickEdge,1);}
        if(c.Click(sub(c.Id("icontab"),i),{x-15,y-15,30,30}))m.Select(s.category,i);
        c.Symbol(x,y,TabIcon(sec.tabs[i].icon),i==chosen?p.accent:p.iconTop,11,1.5f);
    }
    const float xs[4]{b.Right()-131,b.Right()-95,b.Right()-59.5f,b.Right()-21.5f};
    const Icon icons[4]{Icon::Star,Icon::Moon,Icon::Bell,Icon::More};
    for(int i=0;i<4;i++){
        const bool lit=i==0&&favorites;
        if(lit)c.Disc(xs[i],y,13,p.tabPick);
        c.Symbol(xs[i],y,icons[i],lit?p.accent:p.iconTop,12.5f,1.5f);
    }
    c.Disc(xs[2]+8.5f,y-8,2.4f,p.accent);
}

void DrawTopFull(const Canvas& c,Menu& m,Box b,bool& favorites){
    const auto& p=c.Pal();
    auto& s=m.state;
    // the user: a pill whose accent edge runs from the middle of its left end down, along the foot, round the right
    // end and back along the top to the middle (frames 5340-7920)
    const Box pill{b.x+6,b.y+8,94,30};
    c.Fill(pill,p.lyapos,15);
    {
        const float r=15-.8f,cy=pill.y+15,l=pill.x+15,rr=pill.Right()-15;
        auto& d=*c.dl;
        d.PathClear();
        d.PathArcTo(c.P(l,cy),r*c.z,IM_PI,IM_PI/2,12);
        d.PathArcTo(c.P(rr,cy),r*c.z,IM_PI/2,-IM_PI/2,20);
        d.PathLineTo(c.P(pill.x+53,pill.y+.8f));
        d.PathStroke(c.C(p.lyaposEdge),0,1.6f*c.z);
    }
    oni_profile::draw(c.dl,c.P(pill.x+5,pill.y+3),24*c.z,c.C(white));
    c.Text(pill.x+39,pill.y+15.5f,oni_profile::name,p.entry,Label);
    // the tabs: pills 30 high, 4 apart, around the middle of the row
    const auto& sec=Sections(s.category);
    float total=-4;
    for(int i=0;i<sec.tabCount;i++)total+=c.Width(sec.tabs[i].name,Label)+31.5f+4;
    float x=b.x+b.w/2-3-total/2;
    for(int i=0;i<sec.tabCount;i++){
        const float tw=c.Width(sec.tabs[i].name,Label);
        const Box tab{x,b.y+8,tw+31.5f,30};
        const bool chosen=s.tab[s.category]==i;
        const float t=c.Ease(sub(c.Id("tab"),i),chosen?1.f:0.f,motion::hover);
        if(c.Click(sub(c.Id("tabclick"),i),tab))m.Select(s.category,i);
        if(t>.01f){
            c.Fill(tab,alpha(p.tabPick,t*float(p.tabPick>>24)/255),15);
            c.Frame(tab,alpha(p.tabPickEdge,t*float(p.tabPickEdge>>24)/255),15);
        }
        c.Symbol(tab.x+12,tab.y+15,TabIcon(sec.tabs[i].icon),mix(p.iconTop,p.accent,t),11,1.5f);
        c.Text(tab.x+23.5f,tab.y+15.5f,sec.tabs[i].name,mix(p.entry,p.tabPickText,t),Label);
        x+=tab.w+4;
    }
    // star (only the favourites), moon (the Appearance popup), bell, more
    const float y=b.y+23;
    const float xs[4]{b.Right()-131,b.Right()-95,b.Right()-59.5f,b.Right()-21.5f};
    c.run->moon={xs[1],y};
    c.run->moonSide=0;
    const Icon icons[4]{Icon::Star,Icon::Moon,Icon::Bell,Icon::More};
    for(int i=0;i<4;i++){
        const Box hit{xs[i]-13,y-13,26,26};
        const bool lit=i==0&&favorites;
        if(lit)c.Disc(xs[i],y,13,p.tabPick);
        if(c.Click(sub(c.Id("top"),i),hit)){
            if(i==0)favorites=!favorites;
            if(i==1)m.Appearance(true);
        }
        c.Symbol(xs[i],y,icons[i],lit?p.accent:p.iconTop,12.5f,1.5f);
    }
    c.Disc(xs[2]+8.5f,y-8,2.4f,p.accent);
}

// the tab row: icons only after it docked, the labels grow in when it opens (frames 1157-1175)
void DrawTop(const Canvas& c,Menu& m,Box b,bool& favorites){
    const float t=c.Ease(c.Id("rowopen"),m.state.bar.compact?0.f:1.f,motion::glide);
    if(t<.99f){Canvas a=c.Fade(1-t);a.live=c.live&&t<.5f;DrawTopIcons(a,m,b,favorites);}
    if(t>.01f){Canvas a=c.Fade(t);a.live=c.live&&t>=.5f;DrawTopFull(a,m,b,favorites);}
}

// the tabs as a column or a strip: the user at the top, the tabs, then the four buttons (frames 640, 2600)
void DrawBar(const Canvas& c,Menu& m,Box b,bool& favorites){
    // frame 2600, local to the top of the strip: the user ring at 22.5, a line at 55, the tabs from 87 in steps of
    // 35, the four buttons from the foot up in steps of 36 (the last 25 above it)
    const auto& p=c.Pal();
    auto& s=m.state;
    const float x=b.x+b.w/2;
    c.Disc(x,b.y+22.5f,15.5f,p.lyapos);
    c.Ring(x,b.y+22.5f,15.5f,alpha(p.lyaposEdge,.25f),1.2f);
    {
        auto& d=*c.dl;
        d.PathClear();
        d.PathArcTo(c.P(x,b.y+22.5f),15*c.z,-IM_PI/2,IM_PI*.85f,28);
        d.PathStroke(c.C(p.lyaposEdge),0,1.6f*c.z);
    }
    oni_profile::draw(c.dl,c.P(x-13,b.y+9.5f),26*c.z,c.C(white));
    c.Line(b.x+8,b.y+55,b.Right()-8,b.y+55,p.line);
    const auto& sec=Sections(s.category);
    float y=b.y+87;
    for(int i=0;i<sec.tabCount;i++,y+=35){
        const bool chosen=s.tab[s.category]==i;
        if(chosen){c.Disc(x,y,15.5f,p.tabPick);c.Ring(x,y,15.5f,p.tabPickEdge,1);}
        if(c.Click(sub(c.Id("bartab"),i),{x-15,y-15,30,30}))m.Select(s.category,i);
        c.Symbol(x,y,TabIcon(sec.tabs[i].icon),chosen?p.accent:p.iconTop,11,1.5f);
    }
    const Icon icons[4]{Icon::Star,Icon::Moon,Icon::Bell,Icon::More};
    float yy=b.Bottom()-25-3*36;
    c.run->moon={x,yy+36};
    c.run->moonSide=x<m.state.window.x+m.state.size.x/2?1:-1;
    for(int i=0;i<4;i++,yy+=36){
        const bool lit=i==0&&favorites;
        if(lit)c.Disc(x,yy,13,p.tabPick);
        if(c.Click(sub(c.Id("barbtn"),i),{x-13,yy-13,26,26})){
            if(i==0)favorites=!favorites;
            if(i==1)m.Appearance(true);
        }
        c.Symbol(x,yy,icons[i],lit?p.accent:p.iconTop,12,1.5f);
        if(i==2)c.Disc(x+6,yy-7,2.2f,p.accent);
    }
}

// The sidebar with names (frame 5460, local to its corner): the logo at (43, 24.3), the name and the invite beside
// it, a line at 53.3, the groups at 72, 190.5 and 341.8 with entries 33.1 apart, a line at 393.5 and the pinned
// switches from 432 in steps of 26.5.
void DrawNav(const Canvas& c,Menu& m,Box b){
    const auto& p=c.Pal();
    auto& s=m.state;
    // a panel shorter than its rows (its edge dragged up) cuts them off at its foot (frame 1850)
    c.dl->PushClipRect(c.P(b.x,b.y),c.P(b.Right(),b.Bottom()-2),true);
    Logo(c,b.x+43,b.y+24.3f,16);
    c.Text(b.x+72,b.y+18,"Aster",p.title,Strong);
    c.Text(b.x+72,b.y+32,"discord.gg/code-engine",p.count,Desc);
    c.Line(b.x,b.y+53.3f,b.Right(),b.y+53.3f,p.line);
    struct Group { const char* name; float y; int first,count; };
    static constexpr Group groups[]{{"Gameplay",72,Combat,3},{"Overlays",190.5f,Visuals,4},{"Tools",341.8f,Misc,1}};
    for(const auto& g:groups){
        c.Text(b.x+16,b.y+g.y,g.name,p.dim,Label);
        for(int k=0;k<g.count;k++){
            const int i=g.first+k;
            const float y=b.y+g.y+26.3f+33.1f*float(k);
            const Box row{b.x+7,y-15,176,30};
            const bool chosen=s.category==i;
            const float t=c.Ease(sub(c.Id("entry"),i),chosen?1.f:0.f,motion::hover);
            const float hover=c.Ease(sub(c.Id("entryhover"),i),c.Hot(row)&&!chosen?1.f:0.f,motion::hover);
            if(c.Click(sub(c.Id("entryclick"),i),row))m.Select(i);
            if(hover>.01f)c.Fill(row,alpha(p.pick,.35f*hover),15);
            if(t>.01f){
                c.Fill(row,alpha(p.pick,t),15);
                c.Frame(row,alpha(p.pickEdge,t),15);
                c.Fill({b.x+151,y-7.5f,20,15},alpha(p.countBox,t),5);
                c.Disc(b.x+176,y,1.5f,alpha(p.accent,t));
            }
            c.Symbol(b.x+28.5f,y,SectionIcon(i),mix(p.icon,p.accent,t),12,1.5f);
            c.Text(b.x+43.5f,y,Sections(i).name,mix(p.entry,p.pickText,t),Label);
            char n[8];
            std::snprintf(n,sizeof n,"%d",Sections(i).count);
            c.Text(b.x+169,y,n,mix(p.count,p.countText,t),Label,1,10.5f);
        }
    }
    // the section of the pinned switches; it fades out with its line where the reference loses it (frames 10160-10180)
    const Box pinHeader{b.x+8,b.y+395,b.w-16,24};
    if(!c.run->frozen&&b.h>=419&&c.Click(c.Id("pin-visibility"),pinHeader))s.pins=!s.pins;
    if(!s.pins||c.Hot(pinHeader)){
        const float x=b.Right()-17,y=b.y+407;
        c.Line(x-4,y,x+4,y,p.dim);
        if(!s.pins)c.Line(x,y-4,x,y+4,p.dim);
    }
    const float pins=c.Ease(c.Id("pins"),s.pins?1.f:0.f,motion::hover);
    if(pins<.01f){c.dl->PopClipRect();return;}
    const Canvas f=c.Fade(pins);
    f.Line(b.x,b.y+393.5f,b.Right(),b.y+393.5f,p.line);
    f.Text(b.x+16,b.y+407,"Pinned controls",p.dim,Label);
    for(size_t i=0;i<s.pinned.size();i++){
        const float y=b.y+432+26.5f*float(i);
        const int which=s.pinned[i];
        const Box row{b.x+7,y-12,140,24};
        f.Symbol(b.x+28.5f,y,SectionIcon(PinnedCategory(which)),p.accent,11,1.5f);
        f.Text(b.x+44,y,PinnedCard(which).title,p.entry,Label);
        // the name opens the settings of the switch (frame 3040)
        const ImGuiID id=PinId(which);
        if(c.Click(sub(c.Id("pinopen"),which),row))OpenSettings(c,PinnedCard(which),id,row,PinnedCategory(which));
        // the pinned switch is the switch of its card
        const int kept=c.run->store.GetInt(sub(id,2),0);
        bool on=kept?kept==1:PinnedCard(which).on;
        const bool before=on;
        f.Switch(b.x+181,y,sub(id,12),on);
        if(on!=before)c.run->store.SetInt(sub(id,2),on?1:2);
    }
    c.dl->PopClipRect();
}

// the sidebar as a strip of icons (frame 2600, local to its top): the logo at 25, a line at 53, the entries from 79 in
// steps of 33.1 like the rows of the sidebar; the chosen one in a disc with the dot of the sidebar at its right
void DrawNavStrip(const Canvas& c,Menu& m,Box b){
    const auto& p=c.Pal();
    auto& s=m.state;
    const float x=b.x+b.w/2;
    Logo(c,x,b.y+25,16);
    c.Line(b.x+8,b.y+53,b.Right()-8,b.y+53,p.line);
    float y=b.y+79;
    for(int i=0;i<CategoryCount;i++,y+=33.1f){
        const bool chosen=s.category==i;
        if(chosen){c.Disc(x,y,14,p.pick);c.Ring(x,y,14,p.pickEdge,1);c.Disc(x+10.5f,y,1.5f,p.accent);}
        if(c.Click(sub(c.Id("stripentry"),i),{x-14,y-14,28,28}))m.Select(i);
        c.Symbol(x,y,SectionIcon(i),chosen?p.accent:p.icon,11.5f,1.5f);
    }
}

void Panel(const Canvas& c,Box b,float r,ImU32 tint){
    const auto& p=c.Pal();
    c.Shadow(b,r,26,p.shadow);
    const bool light=(p.title&255)<100;
    // The full-size frosted layer should still show through each panel.
    c.Glass(b,alpha(tint,light?.984f:.83f),r);
    c.Frame(b,p.edge,r);
}

// the window edges: 5 units either side of the border take the pointer and resize the window (live only)
void Resize(const Canvas& c,ImVec2 m){
    auto& r=*c.run;
    auto& s=c.S();
    const Box w{s.window.x,s.window.y,s.size.x,s.size.y};
    auto cursor=[](int e){
        if((e&3)&&(e&12))return ((e&1)!=0)==((e&4)!=0)?ImGuiMouseCursor_ResizeNWSE:ImGuiMouseCursor_ResizeNESW;
        return (e&3)?ImGuiMouseCursor_ResizeEW:ImGuiMouseCursor_ResizeNS;
    };
    if(r.resize){
        if(!ImGui::IsMouseDown(0)){r.resize=0;return;}
        const float dx=m.x-r.resizeFrom.x,dy=m.y-r.resizeFrom.y;
        const Box b=r.resizeBox;
        if(r.resize&1){const float n=std::max(minW,b.w-dx);s.window.x=b.Right()-n;s.size.x=n;}
        if(r.resize&2)s.size.x=std::max(minW,b.w+dx);
        if(r.resize&4){const float n=std::max(minH,b.h-dy);s.window.y=b.Bottom()-n;s.size.y=n;}
        if(r.resize&8)s.size.y=std::max(minH,b.h+dy);
        ImGui::SetMouseCursor(cursor(r.resize));
        return;
    }
    if(r.active||std::any_of(r.popups.begin(),r.popups.end(),[](const Popup& p){return p.open;}))return;
    int e=0;
    const bool rows=m.y>w.y-5&&m.y<w.Bottom()+5,cols=m.x>w.x-5&&m.x<w.Right()+5;
    if(rows&&std::abs(m.x-w.x)<5)e|=1;
    if(rows&&std::abs(m.x-w.Right())<5)e|=2;
    if(cols&&std::abs(m.y-w.y)<5)e|=4;
    if(cols&&std::abs(m.y-w.Bottom())<5)e|=8;
    if(!e)return;
    ImGui::SetMouseCursor(cursor(e));
    if(ImGui::IsMouseClicked(0)&&!r.swallow){r.resize=e;r.resizeFrom=m;r.resizeBox=w;r.taken=true;}
}

// where a dragged module lands: above the window the tab row (tabs only), beside it a strip, in it a column
int Zone(const State& s,ImVec2 m,bool nav){
    const Box w{s.window.x,s.window.y,s.size.x,s.size.y};
    if(!nav&&m.y<w.y+40&&m.x>w.x&&m.x<w.Right())return Top;
    if(m.x<w.x)return OutLeft;
    if(m.x>w.Right())return OutRight;
    return m.x<w.x+w.w/2?InLeft:InRight;
}

// where a held module is drawn: under the pointer, or on the path of a replayed drag (smoothstep in time)
ImVec2 Carried(Module& mod,ImVec2 m,float dt){
    if(mod.carryAge<0)return {m.x+mod.grab.x,m.y+mod.grab.y};
    mod.carryAge+=dt;
    float t=unit(mod.carryAge/mod.carryTime);
    t=t*t*(3-2*t);
    return {mod.carryFrom.x+(mod.carryTo.x-mod.carryFrom.x)*t,mod.carryFrom.y+(mod.carryTo.y-mod.carryFrom.y)*t};
}

// picks a module up when the button goes down on a free part of it and nothing else took the click
void Pick(const Canvas& c,Module& mod,Box shown,ImVec2 m){
    auto& r=*c.run;
    if(r.scripted||r.taken||r.swallow||r.resize||mod.dock==Held||!ImGui::IsMouseClicked(0)||!c.Over(shown))return;
    mod.was=mod.dock;
    mod.dock=Held;
    mod.grab={shown.x-m.x,shown.y-m.y};
    r.taken=true;
}
void Drop(Menu& menu,bool nav,ImVec2 m){
    auto& mod=nav?menu.state.nav:menu.state.bar;
    if(mod.dock!=Held||ImGui::IsMouseDown(0))return;
    const int zone=Zone(menu.state,m,nav);
    mod.dock=mod.was;
    menu.Place(nav,zone,nav&&(zone==OutLeft||zone==OutRight));
}

// The cards of the page in two columns, 14.5 from the left of the panel and 7 apart, 21 free at the right with the
// scroll bar (3 wide, 16 from the edge); rows 7.5 apart, the first 10 below the top (frames 5460, 8500).
void DrawCards(const Canvas& c,Menu& menu,Box b){
    auto& r=*c.run;
    auto& s=menu.state;
    const auto& p=c.Pal();
    const int page=s.category*3+s.tab[s.category];
    const auto& tab=Sections(s.category).tabs[s.tab[s.category]];
    auto& order=r.order[page];
    if(int(order.size())!=tab.count){order.resize(size_t(tab.count));std::iota(order.begin(),order.end(),0);}
    std::vector<int> list;
    for(int i:order)if(!s.favorites||StarOf(c,tab.cards[i],CardId(page,i))==1)list.push_back(i);
    const float colW=std::max(60.f,(b.w-42.5f)/2),x0=b.x+14.5f,x1=x0+colW+7;
    std::vector<float> heights(list.size());
    for(size_t i=0;i<list.size();i++)heights[i]=CardHeight(c,tab.cards[list[i]],colW);
    float content=10;
    std::vector<float> rowY,rowH;
    for(size_t i=0;i<list.size();i+=2){
        const float h=std::max(heights[i],i+1<list.size()?heights[i+1]:0.f);
        rowY.push_back(content);rowH.push_back(h);
        content+=h+7.5f;
    }
    content+=2.5f;
    float& goal=s.scroll[s.category];
    const float most=std::max(0.f,content-b.h);
    if(!r.scripted&&c.Over(b)&&ImGui::GetIO().MouseWheel!=0)goal-=ImGui::GetIO().MouseWheel*60;
    goal=std::clamp(goal,0.f,most);
    const float shown=c.Ease(sub(c.Id("scroll"),page),goal,r.scripted?1000.f:16.f);
    // the page: the new one fades in over 0.17 s after 0.05 s (frames 5335-5350)
    const float fade=unit((r.age-.05f)/.17f);
    auto cc=c.Fade(fade);
    cc.clip={b.x,b.y,b.Right(),b.Bottom()};
    c.dl->PushClipRect(c.P(b.x,b.y),c.P(b.Right(),b.Bottom()),true);
    const ImVec2 m=c.Mouse();
    int lifted=-1;
    Box liftBox{};
    for(size_t i=0;i<list.size();i++){
        const size_t row=i/2;
        const Box box{i%2?x1:x0,b.y+rowY[row]-shown,colW,rowH[row]};
        const ImGuiID id=CardId(page,list[i]);
        // a card glides to a new place when the order changes (5800, 6100); its place in the page glides, so that
        // scrolling and moving the window carry it at once
        const float speed=r.cut?1000.f:motion::glide;
        const Box at{b.x+cc.Ease(sub(id,10),box.x-b.x,speed),b.y-shown+cc.Ease(sub(id,11),rowY[row],speed),box.w,box.h};
        if(list[i]<64)r.cardBox[list[i]]=at;
        if(list[i]==r.lift){lifted=list[i];liftBox=box;continue;}
        if(at.Bottom()<b.y-4||at.y>b.Bottom()+4)continue;
        DrawCard(cc,tab.cards[list[i]],id,at,s.category);
        // drag and drop: the button goes down on a free part of the card
        if(!r.scripted&&!r.taken&&!r.swallow&&ImGui::IsMouseClicked(0)&&cc.Over(at)){
            r.lift=list[i];r.liftGrab={at.x-m.x,at.y-m.y};r.taken=true;
        }
    }
    // the card under the pointer: drawn last, the others make room where it would land
    if(lifted>=0){
        const Box held{m.x+r.liftGrab.x,m.y+r.liftGrab.y,liftBox.w,liftBox.h};
        if(!r.scripted){
            size_t best=0;float bestD=1e9f;
            for(size_t i=0;i<list.size();i++){
                const Box slot{i%2?x1:x0,b.y+rowY[i/2]-shown,colW,rowH[i/2]};
                const float d=std::hypot(slot.Center().x-held.Center().x,slot.Center().y-held.Center().y);
                if(d<bestD){bestD=d;best=i;}
            }
            auto it=std::find(order.begin(),order.end(),lifted);
            const int target=list[best];
            if(target!=lifted&&it!=order.end()){
                order.erase(it);
                order.insert(std::find(order.begin(),order.end(),target)+(best>size_t(std::find(list.begin(),list.end(),lifted)-list.begin())?1:0),lifted);
            }
            if(!ImGui::IsMouseDown(0))r.lift=-1;
        }
        cc.Shadow(held,15,22,p.shadow);
        DrawCard(cc.Fade(.97f),tab.cards[lifted],CardId(page,lifted),held,s.category);
        cc.Ease(sub(CardId(page,lifted),10),held.x-b.x,1000);
        cc.Ease(sub(CardId(page,lifted),11),held.y-(b.y-shown),1000);
    }
    r.cut=false;
    c.dl->PopClipRect();
    if(most>0){
        const float track=b.h-22,thumb=std::max(30.f,track*b.h/content);
        const float y=b.y+11+(track-thumb)*(shown/most);
        c.Fill({b.Right()-16,y,3,thumb},p.scroll,1.5f);
    }
}

void Scene(const Canvas& c){
    auto& menu=*c.menu;
    auto& r=*c.run;
    auto& s=menu.state;
    const auto& p=c.Pal();
    const Layout& l=r.lay;
    const ImVec2 m=c.Mouse();
    auto out=[](int dock){return dock==OutLeft||dock==OutRight;};
    // strips beside the window lie behind it
    if(out(s.nav.dock)||(s.nav.dock==Held&&out(s.nav.was))){
        if(s.nav.dock!=Held){
            Panel(c,l.nav,s.nav.tall?radius:l.navFull?18.f:20.f,p.side);
            // the open panel beside the window carries its rows 4 lower than the sidebar in the window (frames 300,
            // 2760, 8300: the logo row at 269-273 against 265-269)
            const float shift=s.nav.tall?0.f:4.f;
            if(l.navFull)DrawNav(c,menu,{l.nav.x,l.nav.y+shift,l.nav.w,l.nav.h-shift});else DrawNavStrip(c,menu,l.nav);
            Pick(c,s.nav,{l.nav.x,l.nav.y,l.nav.w,l.navFull?62.f:44.f},m);
        }
    }
    if(out(s.bar.dock)){
        Panel(c,l.bar,20,p.top);
        DrawBar(c,menu,l.bar,s.favorites);
        Pick(c,s.bar,{l.bar.x,l.bar.y,l.bar.w,44},m);
    }
    // the window: the panel of cards, the tab row, the columns
    Panel(c,l.win,radius,p.panel);
    if(l.top.w>0){
        ImDrawFlags corners=0;
        if(std::abs(l.top.x-l.win.x)<1)corners|=ImDrawFlags_RoundCornersTopLeft;
        if(std::abs(l.top.Right()-l.win.Right())<1)corners|=ImDrawFlags_RoundCornersTopRight;
        c.Fill(l.top,alpha(p.top,(p.title&255)<100?.985f:.88f),radius,corners?corners:ImDrawFlags_RoundCornersNone);
        c.Line(l.top.x,l.top.Bottom()-.5f,l.top.Right(),l.top.Bottom()-.5f,p.line);
        DrawTop(c,menu,l.top,s.favorites);
        Pick(c,s.bar,l.top,m);
    }
    const bool navIn=s.nav.dock==InLeft||s.nav.dock==InRight;
    if(navIn){
        ImDrawFlags corners=0;
        const bool atLeft=std::abs(l.nav.x-l.win.x)<1,atRight=std::abs(l.nav.Right()-l.win.Right())<1;
        const bool atTop=std::abs(l.nav.y-l.win.y)<1;
        if(atLeft)corners|=ImDrawFlags_RoundCornersBottomLeft|(atTop?ImDrawFlags_RoundCornersTopLeft:0);
        if(atRight)corners|=ImDrawFlags_RoundCornersBottomRight|(atTop?ImDrawFlags_RoundCornersTopRight:0);
        if(!l.navFull||l.nav.w<=navStripIn+1){
            c.Fill(l.nav,alpha(p.side,(p.title&255)<100?.985f:.88f),radius,corners?corners:ImDrawFlags_RoundCornersNone);
            const float edge=s.nav.dock==InLeft?l.nav.Right()-.5f:l.nav.x+.5f;
            c.Line(edge,l.nav.y,edge,l.nav.Bottom(),p.line);
            DrawNavStrip(c,menu,l.nav);
        }else{
            c.Fill(l.nav,alpha(p.side,(p.title&255)<100?.985f:.88f),radius,corners?corners:ImDrawFlags_RoundCornersNone);
            const float edge=s.nav.dock==InLeft?l.nav.Right()-.5f:l.nav.x+.5f;
            c.Line(edge,l.nav.y,edge,l.nav.Bottom(),p.line);
            DrawNav(c,menu,l.nav);
        }
        Pick(c,s.nav,{l.nav.x,l.nav.y,l.nav.w,54},m);
    }
    if(s.bar.dock==InLeft||s.bar.dock==InRight){
        const float edge=s.bar.dock==InLeft?l.bar.Right()-.5f:l.bar.x+.5f;
        c.Line(edge,l.bar.y,edge,l.bar.Bottom(),p.line);
        DrawBar(c,menu,l.bar,s.favorites);
        Pick(c,s.bar,{l.bar.x,l.bar.y,l.bar.w,44},m);
    }
    DrawCards(c,menu,l.cards);
    // a module under the pointer, in the shape it had
    if(s.nav.dock==Held){
        const bool full=!s.nav.compact;     // it keeps its shape while held: open (frames 214, 2912) or a strip (2250)
        const ImVec2 at=Carried(s.nav,m,r.dt);
        const Box b{at.x,at.y,full?navW:navStripOut,full?std::max(navStripH+190,l.win.h-topH):navStripH};
        r.lay.nav=b;
        Panel(c,b,18,p.side);
        if(full)DrawNav(c,menu,b);else DrawNavStrip(c,menu,b);
        if(c.live&&!r.scripted)Drop(menu,true,m);
    }
    if(s.bar.dock==Held){
        const bool row=s.bar.was==Top;
        const ImVec2 at=Carried(s.bar,m,r.dt);
        const Box b{at.x,at.y,row?l.win.w:barStripOut,row?topH:barStripH};
        r.lay.bar=b;
        Panel(c,b,row?topH/2:20,p.top);
        if(row)DrawTop(c,menu,b,s.favorites);else DrawBar(c,menu,b,s.favorites);
        if(c.live&&!r.scripted)Drop(menu,false,m);
    }
    DrawPopups(c);
}
}

Menu::Menu(const Assets& a):assets(a),run(std::make_unique<Runtime>()){
    for(int i=0;i<CategoryCount;i++)state.tab[i]=Sections(i).first;
    run->pal=aster::Theme(state.theme);
    run->themeFrom=state.theme;
}
Menu::~Menu()=default;
float Menu::Scale()const{return run->z;}
ImVec4 Menu::Window()const{return {state.window.x,state.window.y,state.size.x,state.size.y};}
void Menu::Window(ImVec4 box){
    // a move carries everything that is shown along at once (a part that glides keeps gliding); a new size takes the
    // window, the row and the cards to their places at once, as the edges do
    auto& r=*run;
    const ImVec2 d{box.x-state.window.x,box.y-state.window.y};
    if(r.shown)for(Box* b:{&r.lay.win,&r.lay.top,&r.lay.nav,&r.lay.bar,&r.lay.cards})if(b->w>0){b->x+=d.x;b->y+=d.y;}
    state.window={box.x,box.y};
    if(box.z>0&&(box.z!=state.size.x||box.w!=state.size.y)){state.size={box.z,box.w};r.snap=true;r.cut=true;}
    r.row=state.bar.dock==Top;
}
std::vector<ImVec4> Menu::Solid()const{
    std::vector<ImVec4> out;
    const float z=run->z;
    auto add=[&](Box b){if(b.w>0&&b.h>0)out.push_back({b.x*z,b.y*z,b.Right()*z,b.Bottom()*z});};
    add(run->lay.win.Grow(8));
    add(run->lay.nav);
    add(run->lay.bar);
    for(const auto& p:run->popups)if(p.open)add(p.modal?Box{0,0,1e5f,1e5f}:p.box);
    return out;
}
void Menu::Select(int category,int tab){
    auto& r=*run;
    category=std::clamp(category,0,CategoryCount-1);
    const int t=tab<0?state.tab[category]:std::clamp(tab,0,Sections(category).tabCount-1);
    if(category==state.category&&t==state.tab[category])return;
    r.from=state.category;
    r.fromTab=state.tab[state.category];
    state.category=category;
    state.tab[category]=t;
    r.age=0;
}
void Menu::Theme(int theme,ImVec2 from){
    auto& r=*run;
    theme=std::clamp(theme,0,ThemeCount-1);
    if(theme==state.theme)return;
    r.themeFrom=state.theme;
    state.theme=theme;
    r.revealAge=0;
    // the new theme grows from the middle of the window, wherever the click was; with the tab row on top from the middle
    // of what lies below it, as the strips do (frames 4602-4606: 968,519; 8152-8156: 967,506; 11099-11103: 971,481)
    const float top=state.window.y,bottom=state.window.y+state.size.y;
    r.revealAt={state.window.x+state.size.x/2,state.grown?(top+rowGrowth+bottom)/2:(top+bottom)/2};
    if(from.x<-1000)r.revealAge=1000;   // no reveal: the colours change at once (a cut of the video)
}
ImVec2 Menu::Corner(bool bar)const{
    const auto& l=run->lay;
    const Box& b=bar?(state.bar.dock==Top?l.top:l.bar):l.nav;
    return {b.x,b.y};
}
// a drag of the replay where the pointer of the recording is lost (light theme): picked up here, carried on a smooth
// path to the corner the module will have at its place
void Menu::Carry(bool bar,int was,int target,bool compact,float seconds){
    auto& m=bar?state.bar:state.nav;
    State t=state;
    auto& tm=bar?t.bar:t.nav;
    tm.dock=target;tm.compact=compact;tm.tall=false;tm.outH=0;
    const Layout l=Arrange(t,{-1e4f,-1e4f},{});
    const Box& b=bar?(target==Top?l.top:l.bar):l.nav;
    m.carryFrom=Corner(bar);
    m.carryTo={b.x,b.y};
    m.keep=false;
    m.carryAge=0;
    m.carryTime=std::max(seconds,1.f/60);
    m.was=was;
    m.dock=Held;
}
// the same, but to a corner where it stays held until it is placed (frames 207-247, 8217-8272: the sidebar hangs over
// the window's edge for a while before it is let go)
void Menu::CarryTo(bool bar,int was,ImVec2 corner,float seconds,bool keep){
    auto& m=bar?state.bar:state.nav;
    m.keep=keep;
    m.carryFrom=Corner(bar);
    m.carryTo=corner;
    m.carryAge=0;
    m.carryTime=std::max(seconds,1.f/60);
    m.was=was;
    m.dock=Held;
}
void Menu::Place(bool nav,int dock,bool compact,bool tall,float outH){
    auto& m=nav?state.nav:state.bar;
    m.carryAge=-1;
    if(nav)m.outH=outH;
    if(!nav&&(dock==InLeft||dock==InRight||dock==OutLeft||dock==OutRight||dock==Top))m.dock=dock;
    if(nav&&dock!=Top)m.dock=dock;
    m.compact=compact&&(nav||dock==Top);
    m.tall=nav&&tall&&(dock==OutLeft||dock==OutRight);
    // two modules in one column: the one that was there moves to the other side
    if(state.nav.dock==state.bar.dock&&state.nav.dock!=Held){
        auto& other=nav?state.bar:state.nav;
        other.dock=other.dock==InLeft?InRight:other.dock==InRight?InLeft:other.dock==OutLeft?OutRight:OutLeft;
    }
}
void Menu::Script(bool on){run->scripted=on;}
void Menu::ClosePopups(){for(auto& p:run->popups)p.open=false;}
void Menu::Move(int card,int position){
    auto& order=run->order[state.category*3+state.tab[state.category]];
    const auto it=std::find(order.begin(),order.end(),card);
    if(it==order.end())return;
    order.erase(it);
    order.insert(order.begin()+std::clamp(position,0,int(order.size())),card);
}
void Menu::Lift(int card){
    auto& r=*run;
    const auto& io=ImGui::GetIO();
    if(card>=0&&card<64)r.liftGrab={r.cardBox[card].x-io.MousePos.x/r.z,r.cardBox[card].y-io.MousePos.y/r.z};
    r.lift=card;
}
void Menu::Switch(int card,bool on){
    run->store.SetInt(sub(CardId(state.category*3+state.tab[state.category],card),2),on?1:2);
}
void Menu::Star(int card,int star){
    run->store.SetInt(sub(CardId(state.category*3+state.tab[state.category],card),20),star);
}
void Menu::Paint(int card,Color color){
    run->colors[CardId(state.category*3+state.tab[state.category],card)]=color;
}
void Menu::Appearance(bool open){
    auto& r=*run;
    const ImGuiID id=ImHashStr("appearance");
    if(!open){if(auto* p=r.Find(id))p->open=false;return;}
    const Canvas c{this,&r,ImGui::GetBackgroundDrawList(),{0,0},r.z};
    // frame 4560: 11.6 left of the moon and 23.7 below it; beside a strip of tabs it opens towards the window
    ImVec2 corner{r.moon.x-11.6f,r.moon.y+23.7f};
    // beside a strip outside the window it hangs lower, at the same height as beside a strip inside (frame 8950)
    const bool outside=state.bar.dock==OutLeft||state.bar.dock==OutRight;
    const float y=outside?r.moon.y-30:r.moon.y-225+40;
    if(r.moonSide>0)corner={r.moon.x+30,y};
    if(r.moonSide<0)corner={r.moon.x-30-243,y};
    OpenAppearance(c,corner);
}
void Menu::Picker(int card,bool open){
    auto& r=*run;
    const ImGuiID id=CardId(state.category*3+state.tab[state.category],card);
    if(!open){if(auto* p=r.Find(sub(id,6)))p->open=false;return;}
    const Canvas c{this,&r,ImGui::GetBackgroundDrawList(),{0,0},r.z};
    auto found=r.colors.find(id);
    if(found==r.colors.end())return;
    const ImVec2 dot{r.store.GetFloat(sub(id,30)),r.store.GetFloat(sub(id,31))};
    OpenPicker(c,sub(id,6),{dot.x+12,dot.y+5-205},&found->second);
}
void Menu::Settings(int card,bool open){
    auto& r=*run;
    const bool pin=card<0;
    const int which=pin?-1-card:card;
    const int page=state.category*3+state.tab[state.category];
    const ImGuiID id=pin?PinId(which):CardId(page,which);
    if(!open){if(auto* p=r.Find(sub(id,41)))p->open=false;return;}
    const Canvas c{this,&r,ImGui::GetBackgroundDrawList(),{0,0},r.z};
    if(pin){
        // the row of the pinned switch in the sidebar (DrawNav)
        const auto it=std::find(state.pinned.begin(),state.pinned.end(),which);
        const float y=r.lay.nav.y+432+26.5f*float(it-state.pinned.begin());
        OpenSettings(c,PinnedCard(which),id,{r.lay.nav.x+7,y-12,140,24},PinnedCategory(which));
    }else{
        const auto& tab=Sections(state.category).tabs[state.tab[state.category]];
        OpenSettings(c,tab.cards[std::clamp(which,0,tab.count-1)],id,r.cardBox[std::clamp(which,0,63)],state.category);
    }
}
void Menu::SettingsValue(int option,float value){run->store.SetFloat(sub(run->settings,100+option),value);}

void Menu::Draw(ImVec2 stage){
    auto& r=*run;
    auto& io=ImGui::GetIO();
    r.dt=std::clamp(io.DeltaTime,0.f,.1f);
    r.clock+=r.dt;
    r.age+=r.dt;
    r.revealAge+=r.dt;
    r.z=stage.x>0?io.DisplaySize.x/stage.x:1;
    r.origin={0,0};
    r.taken=false;
    r.swallow=false;
    if(state.hidden)return;
    // the key of the menu hides it; the host shows it again with the same key (a hot key while the window is hidden)
    if(ImGui::IsKeyPressed(state.menuKey,false)){state.hidden=true;return;}
    auto* dl=ImGui::GetBackgroundDrawList();
    Canvas c{this,&r,dl,{0,0},r.z};
    // a click outside an open popup closes it and does nothing else
    const bool popupOpen=std::any_of(r.popups.begin(),r.popups.end(),[](const Popup& p){return p.open;});
    if(popupOpen&&(ImGui::IsMouseClicked(0)||ImGui::IsMouseClicked(1))){
        const ImVec2 mouse{io.MousePos.x/r.z,io.MousePos.y/r.z};
        bool inside=false;
        for(auto it=r.popups.rbegin();it!=r.popups.rend();++it)if(it->open){
            inside=it->box.Has(mouse);
            break;
        }
        if(!inside){
            for(auto it=r.popups.rbegin();it!=r.popups.rend();++it)if(it->open){it->open=false;break;}
            r.swallow=true;
        }
    }
    // the tab row sits on top of the window: the window grows by 47 when the row docks there and shrinks by as much
    // as soon as it is lifted off (frames 390-400, 2600 and 5460: 647 and 694 high with the same foot)
    const bool row=state.bar.dock==Top;
    if(r.shown&&row!=r.row&&!r.scripted){
        const float d=row?rowGrowth:-rowGrowth;
        state.window.y-=d;
        state.size.y+=d;
        state.grown=row;
    }
    r.row=row;
    const ImVec2 pointer=ImGui::IsMousePosValid()?ImVec2{io.MousePos.x/r.z,io.MousePos.y/r.z}:ImVec2{-1e4f,-1e4f};
    // the window edges resize it (live only)
    if(!r.scripted)Resize(c,pointer);
    if(!r.scripted&&state.nav.dock==Held)state.nav.keep=Zone(state,pointer,true)==state.nav.was;
    const Layout goal=Arrange(state,r.scripted?ImVec2{-1e4f,-1e4f}:pointer,r.lay.nav);
    if(!r.shown)r.lay=goal;
    else{
        r.lay.win=Glide(r.lay.win,goal.win,r.dt);
        r.lay.top=Glide(r.lay.top,goal.top,r.dt);
        r.lay.nav=state.nav.dock==Held?goal.nav:Glide(r.lay.nav,goal.nav,r.dt);
        r.lay.bar=state.bar.dock==Held?goal.bar:Glide(r.lay.bar,goal.bar,r.dt);
        r.lay.cards=Glide(r.lay.cards,goal.cards,r.dt);
        r.lay.navFull=goal.navFull;
    }
    if(r.resize||r.snap){r.snap=false;r.lay.win=goal.win;r.lay.top=goal.top;r.lay.cards=goal.cards;if(state.nav.dock==InLeft||state.nav.dock==InRight)r.lay.nav=goal.nav;
        if(state.bar.dock==InLeft||state.bar.dock==InRight)r.lay.bar=goal.bar;}
    r.shown=true;
    // the new theme in a circle whose radius runs to .76 of the window's diagonal on an ease-out cubic of 1 s: about
    // 35 px a frame at first, past the farthest corner after some 20 frames (27 reveals, work/reveal-scan.csv)
    float far=0;
    for(const Box& b:{r.lay.win,r.lay.nav,r.lay.bar}){
        if(b.w<=0)continue;
        for(ImVec2 q:{ImVec2{b.x,b.y},ImVec2{b.Right(),b.y},ImVec2{b.x,b.Bottom()},ImVec2{b.Right(),b.Bottom()}})
            far=std::max(far,std::hypot(q.x-r.revealAt.x,q.y-r.revealAt.y));
    }
    for(const auto& p:r.popups)if(p.open)for(ImVec2 q:{ImVec2{p.box.x,p.box.y},ImVec2{p.box.Right(),p.box.Bottom()},ImVec2{p.box.x,p.box.Bottom()},ImVec2{p.box.Right(),p.box.y}})
        far=std::max(far,std::hypot(q.x-r.revealAt.x,q.y-r.revealAt.y));
    const float t=unit(r.revealAge/motion::reveal),e=1-(1-t)*(1-t)*(1-t);
    const float radiusNow=motion::revealReach*std::hypot(r.lay.win.w,r.lay.win.h)*e;
    const bool reveal=r.themeFrom!=state.theme&&r.revealAge<motion::reveal&&radiusNow<far+2;
    r.pal=aster::Theme(reveal?r.themeFrom:state.theme);
    Scene(c);
    if(reveal){
        r.pal=aster::Theme(state.theme);
        r.frozen=true;
        Canvas again=c;
        again.live=false;
        if(assets.maskWrite&&assets.maskUse){
            dl->AddCallback(assets.maskWrite,nullptr);
            dl->AddCircleFilled(c.P(r.revealAt.x,r.revealAt.y),radiusNow*r.z,white,128);
            dl->AddCallback(assets.maskUse,nullptr);
            Scene(again);
            if(assets.maskEnd)dl->AddCallback(assets.maskEnd,nullptr);
            dl->AddCallback(ImDrawCallback_ResetRenderState,nullptr);
        }else Scene(again.Fade(radiusNow/std::max(far,1.f)));
        r.frozen=false;
    }else if(r.revealAge>0)r.themeFrom=state.theme;
}
}
