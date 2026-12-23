#include "../headers/widgets.hpp"

namespace aster {
float approach(float value,float goal,float rate,float dt){
    const float next=goal+(value-goal)*std::exp(-rate*dt);
    return std::abs(next-goal)<1e-4f?goal:next;
}
ImU32 alpha(ImU32 color,float amount){return (color&0xffffff)|(static_cast<ImU32>(float(color>>24)*unit(amount)+.5f)<<24);}
ImU32 mix(ImU32 a,ImU32 b,float t){
    ImU32 result=0;
    t=unit(t);
    for(int shift=0;shift<32;shift+=8){
        const float l=float((a>>shift)&255),r=float((b>>shift)&255);
        result|=static_cast<ImU32>(l+(r-l)*t+.5f)<<shift;
    }
    return result;
}
ImU32 pack(const Color& c,bool opaque){return ImGui::ColorConvertFloat4ToU32({c.r,c.g,c.b,opaque?1:c.a});}
Color unpack(ImU32 c){const auto v=ImGui::ColorConvertU32ToFloat4(c);return {v.x,v.y,v.z,v.w};}
Color hsv(float h,float s,float v,float a){Color c;ImGui::ColorConvertHSVtoRGB(h,s,v,c.r,c.g,c.b);c.a=a;return c;}
void tohsv(const Color& c,float& h,float& s,float& v){ImGui::ColorConvertRGBtoHSV(c.r,c.g,c.b,h,s,v);}
Popup* Runtime::Find(ImGuiID id){
    for(auto& p:popups)if(p.id==id)return &p;
    return nullptr;
}

Box Lerp(Box a,Box b,float t){return {lerp(a.x,b.x,t),lerp(a.y,b.y,t),lerp(a.w,b.w,t),lerp(a.h,b.h,t)};}

// The presets of the Appearance popup, in the order of its tiles, from the frames named beside them.
const Palette& Theme(int theme){
    // Ocean is measured in frame 5460 where nothing lies on the glass and tuned against the replay; the others carry the
    // differences of their samples to the samples of frame 5460 over it (tools/themes.py), the accent from the switches
    // that are on (the Navy accent pixels of frame 5460); Daylight takes its samples as they are
    static const Palette midnight{  // frame 4560
        rgb(14,18,22),rgb(12,16,20),rgb(18,22,24),rgb(255,255,255,18),rgb(255,255,255,8),rgb(13,17,21),rgb(13,17,21),rgb(255,255,255,3),
        rgb(189,190,193),rgb(110,111,115),rgb(125,129,132),rgb(164,166,171),rgb(107,108,112),rgb(21,26,34),rgb(134,167,158),rgb(24,23,24),
        rgb(220,218,219),rgb(45,64,56),rgb(80,106,119),rgb(199,209,204),rgb(51,85,74),rgb(136,184,158),rgb(136,226,192),rgb(136,226,192,60),
        rgb(10,6,12),rgb(255,255,255,12),rgb(154,154,164),rgb(240,150,90),rgb(102,104,109),rgb(141,142,154),rgb(115,133,134),rgb(0,0,0,110),
        rgb(26,35,38),rgb(136,226,192),rgb(45,68,59),rgb(70,98,115),rgb(188,228,209),rgb(17,11,11),rgb(255,255,255,40)};
    static const Palette daylight{  // frame 8200; side, top, panel, card, key and keyText of frames 300, 4700 and 8300,
                                   // knobOff of frame 4700
        rgb(151,158,171),rgb(201,208,217),rgb(199,206,218),rgb(0,0,0,14),rgb(0,0,0,10),rgb(148,155,166),rgb(205,209,215),rgb(0,0,0,8),
        rgb(42,47,54),rgb(98,103,112),rgb(71,79,92),rgb(72,78,88),rgb(96,104,115),rgb(202,208,214),rgb(97,114,154),rgb(231,235,241),
        rgb(42,47,54),rgb(211,219,241),rgb(177,189,206),rgb(28,37,53),rgb(192,208,233),rgb(108,123,170),rgb(74,106,196),rgb(74,106,196,60),
        rgb(242,252,252),rgb(0,0,0,22),rgb(59,68,86),rgb(240,150,90),rgb(71,79,92),rgb(69,74,86),rgb(118,127,150),rgb(0,0,0,36),
        rgb(206,216,226),rgb(74,106,196),rgb(205,213,237),rgb(177,189,206),rgb(59,67,93),rgb(132,143,169),rgb(0,0,0,40)};
    static const Palette navy{  // frame 5650
        rgb(18,26,40),rgb(17,25,41),rgb(20,26,46),rgb(255,255,255,18),rgb(255,255,255,8),rgb(17,25,39),rgb(17,25,39),rgb(255,255,255,3),
        rgb(210,217,234),rgb(126,135,154),rgb(144,152,167),rgb(185,191,205),rgb(122,128,150),rgb(25,37,61),rgb(109,127,183),rgb(25,31,41),
        rgb(227,230,252),rgb(45,60,99),rgb(76,97,150),rgb(222,233,254),rgb(50,71,125),rgb(120,143,198),rgb(118,158,248),rgb(118,158,248,60),
        rgb(12,23,46),rgb(255,255,255,12),rgb(163,175,201),rgb(240,150,90),rgb(121,127,144),rgb(158,166,188),rgb(109,122,156),rgb(0,0,0,110),
        rgb(27,38,63),rgb(118,158,248),rgb(40,59,92),rgb(66,89,146),rgb(176,195,248),rgb(52,76,113),rgb(255,255,255,40)};
    static const Palette graphite{  // frame 4430
        rgb(16,22,28),rgb(16,22,28),rgb(20,27,33),rgb(255,255,255,18),rgb(255,255,255,8),rgb(15,21,27),rgb(15,21,27),rgb(255,255,255,3),
        rgb(215,221,226),rgb(125,131,137),rgb(137,142,148),rgb(186,192,199),rgb(117,123,129),rgb(24,34,43),rgb(163,167,176),rgb(23,27,27),
        rgb(222,224,230),rgb(60,67,75),rgb(95,107,130),rgb(227,233,241),rgb(72,82,92),rgb(175,186,185),rgb(191,204,214),rgb(191,204,214,60),
        rgb(12,23,43),rgb(255,255,255,12),rgb(155,159,175),rgb(240,150,90),rgb(114,117,125),rgb(152,158,172),rgb(131,142,146),rgb(0,0,0,110),
        rgb(31,39,49),rgb(191,204,214),rgb(58,66,77),rgb(85,99,126),rgb(219,226,232),rgb(76,88,95),rgb(255,255,255,40)};
    static const Palette rose{  // frame 5040
        rgb(19,21,27),rgb(23,20,28),rgb(25,22,29),rgb(255,255,255,18),rgb(255,255,255,8),rgb(18,20,26),rgb(18,20,26),rgb(255,255,255,3),
        rgb(226,220,228),rgb(133,127,136),rgb(138,134,140),rgb(191,186,195),rgb(120,117,123),rgb(30,31,42),rgb(162,147,158),rgb(28,27,28),
        rgb(231,221,228),rgb(71,54,66),rgb(98,92,117),rgb(241,224,234),rgb(87,67,81),rgb(178,154,160),rgb(199,166,182),rgb(199,166,182,60),
        rgb(24,11,35),rgb(255,255,255,12),rgb(159,151,167),rgb(240,150,90),rgb(115,109,117),rgb(158,151,166),rgb(133,134,141),rgb(0,0,0,110),
        rgb(37,31,42),rgb(199,166,182),rgb(69,56,68),rgb(88,84,113),rgb(231,205,216),rgb(18,12,14),rgb(255,255,255,40)};
    static const Palette ocean{  // frame 5460
        rgb(13,17,23),rgb(11,15,19),rgb(13,18,27),rgb(255,255,255,18),rgb(255,255,255,8),rgb(12,16,22),rgb(12,16,22),rgb(255,255,255,3),
        rgb(202,206,210),rgb(115,117,121),rgb(133,137,141),rgb(179,183,187),rgb(112,116,120),rgb(20,25,33),rgb(102,115,160),rgb(23,22,25),
        rgb(220,219,222),rgb(40,47,67),rgb(70,84,120),rgb(250,252,255),rgb(46,58,90),rgb(112,129,170),rgb(100,143,245),rgb(100,143,245,60),
        rgb(11,15,30),rgb(255,255,255,12),rgb(150,151,156),rgb(240,150,90),rgb(110,112,118),rgb(150,154,164),rgb(106,117,148),rgb(0,0,0,110),
        rgb(21,29,41),rgb(100,143,245),rgb(38,49,71),rgb(60,76,116),rgb(170,184,224),rgb(43,62,101),rgb(255,255,255,40)};
    static const Palette indigo{  // frame 4860
        rgb(14,21,29),rgb(14,22,32),rgb(16,23,33),rgb(255,255,255,18),rgb(255,255,255,8),rgb(13,20,28),rgb(13,20,28),rgb(255,255,255,3),
        rgb(208,216,225),rgb(115,123,135),rgb(125,133,145),rgb(177,185,195),rgb(109,114,125),rgb(23,32,46),rgb(129,148,168),rgb(21,27,31),
        rgb(220,224,236),rgb(45,61,84),rgb(77,98,137),rgb(216,229,248),rgb(55,76,106),rgb(137,165,188),rgb(147,186,220),rgb(147,186,220,60),
        rgb(8,18,34),rgb(255,255,255,12),rgb(145,156,179),rgb(240,150,90),rgb(102,108,122),rgb(146,154,170),rgb(118,133,148),rgb(0,0,0,110),
        rgb(23,37,52),rgb(147,186,220),rgb(43,61,84),rgb(67,90,133),rgb(190,213,237),rgb(15,12,11),rgb(255,255,255,40)};
    static const Palette ember{  // frame 8080
        rgb(24,23,24),rgb(27,22,24),rgb(31,25,27),rgb(255,255,255,18),rgb(255,255,255,8),rgb(23,22,23),rgb(23,22,23),rgb(255,255,255,3),
        rgb(221,215,211),rgb(135,127,125),rgb(163,151,149),rgb(193,188,191),rgb(130,120,117),rgb(33,33,34),rgb(198,158,141),rgb(34,28,26),
        rgb(255,255,255),rgb(87,58,45),rgb(115,96,104),rgb(255,233,224),rgb(100,70,54),rgb(194,154,129),rgb(231,171,128),rgb(231,171,128,60),
        rgb(21,17,33),rgb(255,255,255,12),rgb(248,176,139),rgb(240,150,90),rgb(140,126,126),rgb(174,166,178),rgb(134,128,125),rgb(0,0,0,110),
        rgb(45,35,35),rgb(231,171,128),rgb(80,59,48),rgb(105,88,100),rgb(251,209,185),rgb(17,12,11),rgb(255,255,255,40)};
    static const Palette moss{  // frame 8135
        rgb(17,25,26),rgb(17,26,27),rgb(22,29,28),rgb(255,255,255,18),rgb(255,255,255,8),rgb(16,24,25),rgb(16,24,25),rgb(255,255,255,3),
        rgb(212,217,211),rgb(124,132,127),rgb(148,155,149),rgb(183,191,191),rgb(122,125,120),rgb(24,38,37),rgb(165,176,144),rgb(24,31,26),
        rgb(255,255,255),rgb(59,69,52),rgb(94,106,108),rgb(235,241,226),rgb(71,82,63),rgb(155,173,133),rgb(176,196,134),rgb(176,196,134,60),
        rgb(13,25,28),rgb(255,255,255,12),rgb(178,208,141),rgb(240,150,90),rgb(125,130,126),rgb(167,172,179),rgb(123,135,128),rgb(0,0,0,110),
        rgb(28,42,39),rgb(176,196,134),rgb(56,69,47),rgb(84,98,104),rgb(211,223,188),rgb(15,12,11),rgb(255,255,255,40)};
    static const Palette* all[ThemeCount]{&midnight,&daylight,&navy,&graphite,&rose,&ocean,&indigo,&ember,&moss};
    return *all[std::clamp(theme,0,ThemeCount-1)];
}

bool Canvas::Over(Box b)const{
    const auto m=Mouse();
    if(!live||!b.Has(m))return false;
    const auto io=ImGui::GetIO().MousePos;
    const ImVec2 s{(io.x-run->origin.x)/run->z,(io.y-run->origin.y)/run->z};
    if(s.x<clip.x||s.y<clip.y||s.x>=clip.z||s.y>=clip.w)return false;
    if(!depth){
        for(const auto& p:run->popups)if(p.open&&(p.modal||p.box.Has(s)))return false;
    }
    return true;
}
bool Canvas::Hot(Box b)const{return (!run->active||run->active==run->pressed)&&Over(b);}
bool Canvas::Press(Box b,int button)const{
    if(run->swallow||!ImGui::IsMouseClicked(button)||!Hot(b))return false;
    return run->taken=true;
}
bool Canvas::Click(ImGuiID id,Box b)const{
    if(Press(b))run->pressed=id;
    if(run->pressed!=id||!ImGui::IsMouseReleased(0))return false;
    run->pressed=0;
    return Over(b);
}
float Canvas::Ease(ImGuiID id,float goal,float rate)const{
    if(run->frozen)return run->store.GetFloat(id,goal);
    const float value=approach(run->store.GetFloat(id,goal),goal,rate,run->dt);
    run->store.SetFloat(id,value);
    return value;
}

void Canvas::Fill(Box b,ImU32 color,float r,ImDrawFlags corners)const{
    if(b.w>0&&b.h>0&&(C(color)>>24))dl->AddRectFilled(P(b.x,b.y),P(b.Right(),b.Bottom()),C(color),r*z,corners);
}
void Canvas::Frame(Box b,ImU32 color,float r,float width)const{
    const float h=width/2;
    if(b.w>width&&b.h>width&&(C(color)>>24))
        dl->AddRect(P(b.x+h,b.y+h),P(b.Right()-h,b.Bottom()-h),C(color),std::max(0.f,r-h)*z,0,width*z);
}
void Canvas::Gradient(Box b,ImU32 from,ImU32 to,float r,float dx,float dy)const{
    const int first=dl->VtxBuffer.Size;
    Fill(b,white,r);
    const float length=std::max(1e-3f,std::abs(dx)*b.w+std::abs(dy)*b.h);
    const ImVec2 start{dx<0?b.Right():b.x,dy<0?b.Bottom():b.y};
    for(int i=first;i<dl->VtxBuffer.Size;i++){
        auto& v=dl->VtxBuffer[i];
        const auto p=Local(v.pos);
        v.col=alpha(mix(C(from),C(to),((p.x-start.x)*dx+(p.y-start.y)*dy)/length),float(v.col>>24)/255);
    }
}
void Canvas::Glass(Box b,ImU32 tint,float r,ImDrawFlags corners)const{
    if(b.w<=0||b.h<=0)return;
    if(auto tex=menu->assets.backdrop){
        // the backdrop covers the stage; its picture under the box, at the opacity of the box
        const auto p0=P(b.x,b.y),p1=P(b.Right(),b.Bottom());
        const auto& io=ImGui::GetIO();
        const ImVec2 size{io.DisplaySize.x,io.DisplaySize.y};
        dl->AddImageRounded(tex,p0,p1,{p0.x/size.x,p0.y/size.y},{p1.x/size.x,p1.y/size.y},C(alpha(white,1)),r*z,corners);
    }
    const int first=dl->VtxBuffer.Size;
    Fill(b,tint,r,corners);
    // Keep the bevel within the antialiased rounded silhouette.
    const float top=P(0,b.y).y;
    for(int i=first;i<dl->VtxBuffer.Size;i++){
        auto& v=dl->VtxBuffer[i];
        const float t=unit((v.pos.y-top)/(b.h*z));
        v.col=mix(v.col,(v.col&IM_COL32_A_MASK)|0x00fff2eeu,.018f*(1-t));
    }
}
void Canvas::Shadow(Box b,float r,float spread,ImU32 color)const{
    if(!(C(color)>>24))return;
    dl->AddShadowRect(P(b.x,b.y),P(b.Right(),b.Bottom()),C(color),spread*z,{0,spread*z*.25f},ImDrawFlags_ShadowCutOutShapeBackground,r*z);
}
void Canvas::Line(float x,float y,float u,float v,ImU32 color,float width)const{dl->AddLine(P(x,y),P(u,v),C(color),width*z);}
void Canvas::Disc(float x,float y,float r,ImU32 color)const{dl->AddCircleFilled(P(x,y),r*z,C(color),r>12?48:28);}
void Canvas::Ring(float x,float y,float r,ImU32 color,float width)const{dl->AddCircle(P(x,y),r*z,C(color),r>12?64:32,width*z);}
float Canvas::Width(const char* label,Face face,float size)const{
    auto* font=menu->assets.fonts[face];
    return (font?font:ImGui::GetFont())->CalcTextSizeA(size>0?size:faceSize[face],FLT_MAX,0,label).x;
}
void Canvas::Text(float x,float y,const char* label,ImU32 color,Face face,float align,float size)const{
    auto* font=menu->assets.fonts[face]?menu->assets.fonts[face]:ImGui::GetFont();
    const float px=(size>0?size:faceSize[face])*z,k=px/font->FontSize;
    const auto* capital=font->FindGlyph('H');
    const float middle=capital?(capital->Y0+capital->Y1)/2*k:px/2;
    const float left=align!=0?font->CalcTextSizeA(px,FLT_MAX,0,label).x*align:0;
    const ImVec2 p=P(x,y);
    ImVec2 at{p.x-left,p.y-middle};
    if(opacity>.995f)at={std::round(at.x),std::round(at.y)};          // sharp at rest
    dl->AddText(font,px,at,C(color),label);
}
void Canvas::Switch(float right,float y,ImGuiID id,bool& on)const{
    // frame 5460: 25 x 13.5, the knob 4.6 from the end; on: the accent with a dark knob; off: a grey knob on a faint track
    const Box b{right-25,y-6.75f,25,13.5f};
    if(Click(id,b.Grow(3)))on=!on;
    const float t=Ease(id,on?1.f:0.f,motion::toggle);
    const auto& p=Pal();
    Fill(b,mix(p.trackOff,p.accent,t),b.h/2);
    Disc(lerp(b.x+6.6f,b.Right()-6.6f,t),y,4.6f,mix(p.knobOff,p.knob,t));
}
}
