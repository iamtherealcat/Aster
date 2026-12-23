#pragma once
#include "../../thirdparty/imgui/imgui.h"
// Texture handle supplied by the host. A test without a renderer can still lay out the view.
namespace oni_profile {
inline ImTextureID atlas{};
inline constexpr char name[]="oni";
inline void draw(ImDrawList* dl, ImVec2 p, float size, ImU32 tint,float rounding=.5f) {
    if(!atlas || size<=0) return;
    const int frame=int(ImGui::GetTime()*25.0)%58;
    const int x=(frame%8)*40, y=(frame/8)*40;
    dl->AddImageRounded(atlas,p,{p.x+size,p.y+size},
        {(x+1.f)/320,(y+1.f)/320},{(x+39.f)/320,(y+39.f)/320},tint,size*rounding);
}
}

