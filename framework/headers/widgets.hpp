#pragma once
#include "menu.hpp"
#include "../../thirdparty/imgui/imgui_internal.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <deque>
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

namespace aster {
// Icons of the reference, drawn as vectors on a 24 grid (Lucide-like strokes, a few filled shapes).
enum class Icon : int {
    User,Funnel,Swirl,Signal,Star,Moon,Bell,More,Glove,Plane,Face,Ghost,Radar,Grid,Palette,Gear,Comet,Chevron,Check,Close,Grip,
    Reset,Keyboard,Count
};

constexpr ImU32 rgb(int r,int g,int b,int a=255){return IM_COL32(r,g,b,a);}
constexpr ImU32 white=rgb(255,255,255),black=rgb(0,0,0);

// Motion. Rates are per second: value = goal+(value-goal)*exp(-rate*dt).
namespace motion {
constexpr float hover=14,toggle=16,slide=14,glide=13,page=.3f,reveal=1.f,revealReach=.76f;
}
inline float unit(float x){return std::clamp(x,0.f,1.f);}
inline float lerp(float a,float b,float t){return a+(b-a)*t;}
inline ImVec2 lerp(ImVec2 a,ImVec2 b,float t){return {lerp(a.x,b.x,t),lerp(a.y,b.y,t)};}
inline float smooth(float t){t=unit(t);return t*t*(3-2*t);}
float approach(float value,float goal,float rate,float dt);
ImU32 alpha(ImU32 color,float amount);
ImU32 mix(ImU32 a,ImU32 b,float t);
ImU32 pack(const Color& c,bool opaque=true);
Color unpack(ImU32 c);
Color hsv(float h,float s,float v,float a=1);
void tohsv(const Color& c,float& h,float& s,float& v);
inline ImGuiID sub(ImGuiID id,int k){return ImHashData(&k,sizeof k,id);}
inline ImGuiID CardId(int page,int index){return sub(ImHashStr("card"),page*64+index);}   // page: section * 3 + tab

struct Box {
    float x=0,y=0,w=0,h=0;
    float Right()const{return x+w;}
    float Bottom()const{return y+h;}
    ImVec2 Center()const{return {x+w/2,y+h/2};}
    bool Has(ImVec2 p)const{return p.x>=x&&p.x<x+w&&p.y>=y&&p.y<y+h;}
    Box Grow(float a)const{return {x-a,y-a,w+2*a,h+2*a};}
    Box Move(float dx,float dy)const{return {x+dx,y+dy,w,h};}
};
Box Lerp(Box a,Box b,float t);

// The colours of one theme (measured per preset, see canvas.cpp).
struct Palette {
    ImU32 glass,side,top,edge,line,panel,card,cardEdge,title,body,dim,entry,count,chip,chipText,key,keyText,
        pick,pickEdge,pickText,countBox,countText,accent,accentSoft,knob,trackOff,knobOff,star,starOff,icon,iconTop,shadow,
        lyapos,lyaposEdge,tabPick,tabPickEdge,tabPickText,scroll,swatchEdge;
};
const Palette& Theme(int theme);

struct Canvas;
// A popup over everything: the themes, a colour picker, the settings of a card, a list. Boxes in stage units.
struct Popup {
    ImGuiID id=0;
    Box box;
    float age=0;
    bool open=true;
    bool modal=false;                   // the settings window: the menu behind it blurs and takes no input
    std::function<void(Canvas&,Popup&)> content;
};

// where everything sits this frame (stage units)
struct Layout {
    Box win;                            // the window glass
    Box top;                            // the tab row (bar docked Top), else empty
    Box nav;                            // the sidebar: a column of the window or a strip beside it
    Box bar;                            // the tabs as a column or a strip (not Top)
    Box cards;                          // the panel of cards
    bool navFull=true;                  // the sidebar shows its names (a column, or a strip under the pointer)
};

struct Runtime {
    ImGuiStorage store;
    std::deque<Popup> popups;           // a deque: a popup may open another while it is drawn
    ImGuiID active=0,pressed=0;         // the control that is dragged or held down
    bool swallow=false;                 // the click of this frame closed a popup
    bool taken=false;                   // a control used the click
    bool frozen=false;                  // the second drawing of a theme reveal: no input, no easing
    float dt=0;
    double clock=0;
    ImVec2 origin{};                    // screen position of the stage corner
    float z=1;
    int themeFrom=Ocean;                // the theme the reveal covers
    float revealAge=10;                 // seconds since the theme changed
    ImVec2 revealAt{};                  // stage point the new theme grows from
    float age=10;                       // seconds since the page changed
    int from=-1,fromTab=-1;             // the page shown before the change
    bool shown=false;                   // the layout below holds the last frame
    bool row=true;                      // the tab row was on top of the window in the last frame
    bool snap=false;                    // the window got a new size from outside: no gliding this frame
    bool cut=false;                     // the same for the cards (a new take of the replay): they jump to their places
    Layout lay{};                       // as shown: the parts glide to their places
    std::vector<int> order[CategoryCount*3];   // the order of the cards of each page (drag and drop)
    int lift=-1;                        // the card under the pointer (drag and drop), -1 none
    ImVec2 liftGrab{};                  // its corner relative to the pointer
    int resize=0;                       // the window edge that is dragged: bits 1 left, 2 right, 4 top, 8 bottom
    ImVec2 resizeFrom{};
    Box resizeBox{};
    bool scripted=false;                // the replay sets what the recording does not show by clicks
    Box cardBox[64]{};                  // where the cards of the shown page were drawn (stage units)
    std::unordered_map<ImGuiID,Color> colors;   // the colours of the colour cards (the picker writes them)
    ImVec2 moon{};                      // the moon button this frame (stage), and where its popup opens: 0 below, 1 right, -1 left
    int moonSide=0;
    ImGuiID settings=0;                 // the card whose settings window is open
    Palette pal{};
    Popup* Find(ImGuiID id);
};

struct Canvas {
    Menu* menu;
    Runtime* run;
    ImDrawList* dl;
    ImVec2 pos;                         // screen position of the local origin
    float z=1,opacity=1;
    bool live=true;
    int depth=0;                        // 1 inside a popup
    ImGuiID seed=0;
    ImVec4 clip{-1e9f,-1e9f,1e9f,1e9f};  // stage rectangle the pointer may use (the visible part of a scrolled panel)

    State& S()const{return menu->state;}
    const Palette& Pal()const{return run->pal;}
    Canvas At(float x,float y)const{auto c=*this;c.pos=P(x,y);return c;}
    Canvas In(const char* name)const{auto c=*this;c.seed=Id(name);return c;}
    Canvas Fade(float a)const{auto c=*this;c.opacity*=unit(a);return c;}
    ImGuiID Id(const char* name)const{return ImHashStr(name,0,seed);}
    ImVec2 P(float x,float y)const{return {pos.x+x*z,pos.y+y*z};}
    ImVec2 Local(ImVec2 p)const{return {(p.x-pos.x)/z,(p.y-pos.y)/z};}
    ImVec2 Mouse()const{return Local(ImGui::GetIO().MousePos);}
    ImU32 C(ImU32 color)const{return alpha(color,opacity);}

    bool Over(Box b)const;              // the pointer is inside and no popup covers the place
    bool Hot(Box b)const;
    bool Press(Box b,int button=0)const;// the button goes down over the box
    bool Click(ImGuiID id,Box b)const;  // it goes up again over the same box
    float Ease(ImGuiID id,float goal,float rate)const;

    void Fill(Box b,ImU32 color,float r=0,ImDrawFlags corners=0)const;
    void Frame(Box b,ImU32 color,float r=0,float width=1)const;
    void Gradient(Box b,ImU32 from,ImU32 to,float r=0,float dx=1,float dy=0)const;
    void Glass(Box b,ImU32 tint,float r,ImDrawFlags corners=0)const;   // the blurred scene under a tint
    void Shadow(Box b,float r,float spread,ImU32 color)const;
    void Line(float x,float y,float u,float v,ImU32 color,float width=1)const;
    void Disc(float x,float y,float r,ImU32 color)const;
    void Ring(float x,float y,float r,ImU32 color,float width=1)const;
    void Text(float x,float y,const char* text,ImU32 color,Face face=Label,float align=0,float size=0)const;  // y: middle of the capitals
    float Width(const char* text,Face face=Label,float size=0)const;
    void Symbol(float x,float y,Icon icon,ImU32 color,float size=14,float stroke=1.4f)const;   // centred on (x, y)
    void Switch(float right,float y,ImGuiID id,bool& on)const;           // the switch of a card: its right end and middle
};

// the cards of a page (framework/widgets/controls.cpp)
float CardHeight(const Canvas& c,const Card& card,float width);
void DrawCard(const Canvas& c,const Card& card,ImGuiID id,Box box,int category);
int StarOf(const Canvas& c,const Card& card,ImGuiID id);  // the card's star, or the one the store keeps for it
Icon SectionIcon(int category);
Icon TabIcon(int icon);
void Logo(const Canvas& c,float x,float y,float r);    // the round logo with the comet

Popup& OpenPopup(const Canvas& c,ImGuiID id,Box box,std::function<void(Canvas&,Popup&)> content);
void OpenAppearance(const Canvas& c,ImVec2 corner);             // the nine themes
void OpenPicker(const Canvas& c,ImGuiID id,ImVec2 corner,Color* target);
void OpenSettings(const Canvas& c,const Card& card,ImGuiID id,Box from,int category);   // the settings window of a card
void OpenList(const Canvas& c,ImGuiID id,Box under,ImGuiID key,const char* names);
void DrawPopups(const Canvas& c);
// wraps a description into lines of at most width; the last line ends with an ellipsis if more would follow
int Wrap(const Canvas& c,const char* text,float width,int most,std::vector<std::string>* lines);
}
