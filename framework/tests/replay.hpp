#pragma once
#include "../headers/menu.hpp"
#include <cmath>
#include <iterator>
// The inputs of the reference video, 60 frames per second, one step per video frame. The pointer comes from the per-frame
// measurement (reference/cursor.csv via tools/events.py) with the zoom of the editor taken out (reference/camera.csv);
// the clicks and drags from tools/events.py; the layout, the theme and what else the recording sets without a click that
// shows from reference/scene.csv.
namespace aster::tests {
struct Sample { float x,y; };
constexpr int frames=11339;
constexpr float fps=60;
constexpr Sample path[]{
#include "trajectory.inc"
};
enum Kind { Left, Right, Wheel };
struct Event { float frame,length; int kind,value; };
constexpr Event events[]{
#include "inputs.inc"
};
// a change of state that the replay sets at a frame (scene.inc): what, and up to four numbers
enum Set { Window, NavDock, BarDock, Hold, ThemeSet, Page, Scroll, AppearanceSet, PickerSet, SettingsSet, SettingsOption, Move, Lift,
    ClosePopups, Pinned, Fade, Favorites, CardSwitch, CardColor, RowGrown, HoldAt, PinsShown, CardStar };
struct Change { int frame,what; float a,b,c,d; };
constexpr Change changes[]{
#include "scene.inc"
};

// the zoom of the video editor (reference/camera.csv): video pixel = scale * stage pixel + (x, y); speed: how much faster
// than recorded the editor plays the frame (tools/events.py FAST), the replay's clock runs as fast
struct View { float scale,x,y,speed; };
constexpr View cameras[]{
#include "camera.inc"
};

inline ImVec2 Pointer(float frame){
    const int n=int(std::size(path));
    frame=frame<0?0:frame>float(n-1)?float(n-1):frame;
    const int i=frame<float(n-1)?int(frame):n>1?n-2:0;
    const float t=n>1?frame-float(i):0;
    const auto& a=path[i];
    const auto& b=path[n>1?i+1:i];
    if(a.x<-999||b.x<-999)return {a.x,a.y};
    return {a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t};
}
inline bool Shown(int frame){return frame>=0&&frame<int(std::size(path))&&path[frame].x>-1000;}
inline void Input(int frame){
    auto& io=ImGui::GetIO();
    io.ConfigInputTrickleEventQueue=false;
    io.ClearEventsQueue();
    io.DeltaTime=cameras[frame<0?0:frame<int(std::size(cameras))?frame:int(std::size(cameras))-1].speed/fps;
    const auto p=Pointer(float(frame));
    io.AddMousePosEvent(std::floor(p.x+.5f),std::floor(p.y+.5f));
    bool left=false,right=false;
    for(const auto& e:events){
        if(e.frame<0)continue;
        const float now=float(frame);
        const bool held=now>=e.frame&&now<e.frame+e.length;
        if(e.kind==Left&&held)left=true;
        else if(e.kind==Right&&held)right=true;
        else if(e.kind==Wheel&&int(e.frame)==frame)io.AddMouseWheelEvent(0,float(e.value));
    }
    io.AddMouseButtonEvent(0,left);
    io.AddMouseButtonEvent(1,right);
}
}
