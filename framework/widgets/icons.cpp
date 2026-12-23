#include "../headers/widgets.hpp"

// The icons of the reference, redrawn as strokes on a 24 x 24 grid in the manner of Lucide (round joins), a few filled.
// Their shapes follow frame 5460 enlarged six times (work/scan); no icon font on this PC has them.
namespace aster {
namespace {
struct Pen {
    const Canvas& c;
    float x0,y0,k,w;
    ImU32 col;
    ImVec2 P(float x,float y)const{return c.P(x0+x*k,y0+y*k);}
    void L(float a,float b,float u,float v)const{c.dl->AddLine(P(a,b),P(u,v),col,w);}
    void Poly(std::initializer_list<ImVec2> pts,bool closed=false)const{
        for(const auto& p:pts)c.dl->PathLineTo(P(p.x,p.y));
        c.dl->PathStroke(col,closed?ImDrawFlags_Closed:0,w);
    }
    void Fill(std::initializer_list<ImVec2> pts)const{
        for(const auto& p:pts)c.dl->PathLineTo(P(p.x,p.y));
        c.dl->PathFillConvex(col);
    }
    void Rect(float x,float y,float ww,float hh,float r)const{c.dl->AddRect(P(x,y),P(x+ww,y+hh),col,r*k*c.z,0,w);}
    void Circle(float x,float y,float r)const{c.dl->AddCircle(P(x,y),r*k*c.z,col,0,w);}
    void Dot(float x,float y,float r=1.1f)const{c.dl->AddCircleFilled(P(x,y),r*k*c.z,col,12);}
    void Ellipse(float x,float y,float rx,float ry,float a0=0,float a1=360)const{
        c.dl->PathEllipticalArcTo(P(x,y),{rx*k*c.z,ry*k*c.z},0,a0*IM_PI/180,a1*IM_PI/180,24);
        c.dl->PathStroke(col,0,w);
    }
    void Arc(float x,float y,float r,float a0,float a1)const{          // degrees, clockwise on screen
        c.dl->PathArcTo(P(x,y),r*k*c.z,a0*IM_PI/180,a1*IM_PI/180,0);
        c.dl->PathStroke(col,0,w);
    }
    void Eye()const{
        c.dl->PathClear();
        for(int i=0;i<=16;i++){const float t=float(i)/16;c.dl->PathLineTo(P(2+20*t,12-7.2f*std::sin(IM_PI*t)));}
        for(int i=1;i<16;i++){const float t=1-float(i)/16;c.dl->PathLineTo(P(2+20*t,12+7.2f*std::sin(IM_PI*t)));}
        c.dl->PathStroke(col,ImDrawFlags_Closed,w);
    }
};
}

void Canvas::Symbol(float x,float y,Icon icon,ImU32 color,float size,float stroke)const{
    const float k=size/24;
    const Pen p{*this,x-12*k,y-12*k,k,stroke*z,C(color)};
    switch(icon){
    case Icon::User:p.Circle(12,8,4);p.Arc(12,21,7.5f,180,360);p.L(4.5f,21,19.5f,21);break;
    case Icon::Funnel:     // the tab Triggerbot: a cup on a short stem with a band
        p.Poly({{6,4},{18,4},{16,12},{14,14},{14,20},{10,20},{10,14},{8,12}},true);p.L(7,8,17,8);break;
    case Icon::Swirl:      // the tab Smooth Aimbot: an open ring with an arrow into its middle
        p.Arc(12,12,8.5f,-60,250);p.Poly({{12,12},{19,5}});p.Poly({{14.5f,5},{19,5},{19,9.5f}});break;
    case Icon::Signal:     // Radar and Silent Aimbot: a dot between two pairs of arcs
        p.Dot(12,12,1.8f);p.Arc(12,12,5,140,220);p.Arc(12,12,5,-40,40);p.Arc(12,12,9,135,225);p.Arc(12,12,9,-45,45);break;
    case Icon::Star:{
        dl->PathClear();
        for(int i=0;i<10;i++){
            const float a=-IM_PI/2+IM_PI*float(i)/5,r=i%2?4.4f:9.5f;
            dl->PathLineTo(p.P(12+r*std::cos(a),12.8f+r*std::sin(a)));
        }
        if(stroke<=0)dl->PathFillConcave(p.col);
        else dl->PathStroke(p.col,ImDrawFlags_Closed,p.w);
        break;}
    case Icon::Moon:p.Arc(12,12,8.5f,100,350);p.Arc(15.5f,8.5f,6,60,215);break;
    case Icon::Bell:p.Poly({{6,9},{6,14},{4,17},{20,17},{18,14},{18,9}});p.Arc(12,9,6,180,360);p.L(10,20.5f,14,20.5f);break;
    case Icon::More:for(float gy:{5.f,12.f,19.f})p.Dot(12,gy,1.5f);break;
    case Icon::Glove:{     // Combat: a boxing glove, filled (frame 5460, the chosen entry and the chips)
        dl->PathClear();
        dl->PathArcTo(p.P(12.5f,10),7.5f*k*z,IM_PI*0.9f,IM_PI*2.05f,16);
        dl->PathLineTo(p.P(19,15));dl->PathLineTo(p.P(16,18));dl->PathLineTo(p.P(8,18));dl->PathLineTo(p.P(5,13));
        dl->PathFillConcave(p.col);
        dl->AddRectFilled(p.P(8,19.2f),p.P(16.5f,22),p.col,1*k*z);
        dl->AddCircleFilled(p.P(5.2f,11.5f),2.6f*k*z,p.col,12);
        break;}
    case Icon::Plane:p.Poly({{21,3},{3,10},{10,13},{13,20}},true);p.L(10,13,21,3);break;
    case Icon::Face:p.Circle(12,12,9);p.Dot(9,11,1.5f);p.Dot(15,11,1.5f);p.Arc(12,13.5f,3,30,150);break;
    case Icon::Ghost:p.Poly({{5,21},{5,11}});p.Arc(12,11,7,180,360);p.Poly({{19,11},{19,21},{5,21}});p.L(9,13,15,13);break;
    case Icon::Radar:p.Dot(12,12,1.8f);p.Arc(12,12,5,140,220);p.Arc(12,12,5,-40,40);p.Arc(12,12,9,135,225);p.Arc(12,12,9,-45,45);break;
    case Icon::Grid:p.Rect(3.5f,3.5f,7,7,2);p.Rect(13.5f,4,7,6,3);p.Rect(13.5f,13.5f,7,7,2);p.Rect(3.5f,13.5f,7,7,2);break;
    case Icon::Palette:
        p.Arc(12,12,9.2f,-70,250);p.Poly({{15.2f,3.4f},{14,7.5f},{17,11},{21,11.5f}});
        p.Dot(8,8,1.4f);p.Dot(7,13,1.4f);p.Dot(11,6.8f,1.4f);break;
    case Icon::Gear:{
        p.Circle(12,12,3);
        dl->PathClear();
        for(int i=0;i<=48;i++){
            const float a=2*IM_PI*float(i)/48,tooth=std::cos(8*a)>.25f?9.4f:7.8f;
            dl->PathLineTo(p.P(12+tooth*std::cos(a),12+tooth*std::sin(a)));
        }
        dl->PathStroke(p.col,ImDrawFlags_Closed,p.w);
        break;}
    case Icon::Comet:      // the logo: a four-pointed sparkle at the lower left with two trails to the upper right
        p.Fill({{8.5f,8.5f},{10.3f,13.2f},{15,15},{10.3f,16.8f},{8.5f,21.5f},{6.7f,16.8f},{2,15},{6.7f,13.2f}});
        p.Fill({{10.5f,11.5f},{20.5f,3.5f},{21.5f,4.8f},{12.8f,13.5f}});
        p.Fill({{12.8f,16.2f},{22,9.2f},{22.5f,10.6f},{14.2f,18}});break;
    case Icon::Chevron:p.Poly({{6,9},{12,15},{18,9}});break;
    case Icon::Check:p.Poly({{20,6},{9,17},{4,12}});break;
    case Icon::Close:p.L(6,6,18,18);p.L(18,6,6,18);break;
    case Icon::Grip:for(float gx:{9.f,15.f})for(float gy:{6.f,12.f,18.f})p.Dot(gx,gy,1.3f);break;
    case Icon::Reset:p.Arc(12,12,8,-160,150);p.Poly({{3.5f,4.5f},{4.2f,9.3f},{9,8.6f}});break;
    case Icon::Keyboard:p.Rect(2,5,20,14,2.5f);for(float kx:{6.5f,10.f,13.5f,17.5f})p.Dot(kx,9.5f,.9f);p.L(8,14.5f,16,14.5f);break;
    case Icon::Count:break;
    }
}

// The round logo of the header: the accent with the comet in white (frame 5460: 32 wide at (43, 74)).
void Logo(const Canvas& c,float x,float y,float r){
    c.Disc(x,y,r,c.Pal().accent);
    c.Symbol(x+.5f,y+.5f,Icon::Comet,white,r*1.45f,r*.11f);
}

Icon SectionIcon(int category){
    static constexpr Icon icons[CategoryCount]{Icon::Glove,Icon::Plane,Icon::Face,Icon::Ghost,Icon::Radar,Icon::Grid,Icon::Palette,Icon::Gear};
    return icons[std::clamp(category,0,CategoryCount-1)];
}
Icon TabIcon(int icon){return Icon(std::clamp(icon,0,int(Icon::Count)-1));}
}
