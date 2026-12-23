#pragma once
#include "menu.hpp"
#include "widgets.hpp"

namespace aster {
struct FontFile { const void* data=nullptr; int size=0; };       // Inter Medium, Inter 685, Inter Regular
// the file of each face: labels and the chips in Medium, the titles in the weight 685, the descriptions in Regular
constexpr int fontFiles=3;
constexpr int faceFile[FaceCount]{0,1,2,0};
// The recording shows the small text heavier than stb_truetype draws it (frame 5460: the brightest strokes of the
// descriptions 112 against 85, of the entries 181 against 160); the coverage of the glyphs is raised to match.
constexpr float faceWeight[FaceCount]{1.35f,1.1f,1.5f,1.35f};

// Every text role is baked at the size it has on screen, so a new scale bakes the atlas again.
inline bool BuildFonts(Assets& assets,const FontFile (&files)[fontFiles],float scale){
    auto* atlas=ImGui::GetIO().Fonts;
    atlas->Clear();
    for(int i=0;i<FaceCount;i++){
        const auto& f=files[faceFile[i]];
        if(!f.data)return false;
        ImFontConfig cfg;
        cfg.FontDataOwnedByAtlas=false;
        cfg.OversampleH=3;
        cfg.OversampleV=2;
        cfg.RasterizerMultiply=faceWeight[i];
        assets.fonts[size_t(i)]=atlas->AddFontFromMemoryTTF(const_cast<void*>(f.data),f.size,faceSize[i]*scale,&cfg);
        if(!assets.fonts[size_t(i)])return false;
    }
    return atlas->Build();
}
}
