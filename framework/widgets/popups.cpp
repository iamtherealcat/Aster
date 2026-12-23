#include "../headers/widgets.hpp"
#include <cstring>

// The popups: the nine themes of the moon button, the colour picker of a colour card, the settings window of a card and
// the lists. Measured in stage units; frames the editor zoomed (4560: 1.12, 7400: 1.13) are measured after taking the
// zoom out (reference/camera.csv).
namespace aster {
Popup& OpenPopup(const Canvas& c,ImGuiID id,Box box,std::function<void(Canvas&,Popup&)> content){
    auto& r=*c.run;
    if(auto* p=r.Find(id)){p->open=true;p->box=box;p->content=std::move(content);return *p;}
    r.popups.push_back({id,box,0,true,false,std::move(content)});
    return r.popups.back();
}

namespace {
void Panel(Canvas& p,Box all,float r){
    const auto& pal=p.Pal();
    p.Shadow(all,r,22,pal.shadow);
    p.Glass(all,pal.glass,r);
    p.Frame(all,pal.edge,r);
}

// the entries of a '|' list
std::vector<std::string> Split(const char* names){
    std::vector<std::string> out;
    const char* s=names;
    while(s&&*s){
        const char* e=std::strchr(s,'|');
        out.emplace_back(s,e?e:s+std::strlen(s));
        s=e?e+1:nullptr;
    }
    return out;
}
}

// Frame 4560: 243 x 225 below the moon, the title at (8, 17), three rows of three tiles 70.8 x 52.7 from (8, 39), 7.1 and
// 7.6 apart. Each tile is a small picture of its theme: the sidebar, the tab row and a line in the accent; the chosen
// one has an edge in the accent and a check.
void OpenAppearance(const Canvas& c,ImVec2 corner){
    OpenPopup(c,ImHashStr("appearance"),{corner.x,corner.y,243,225},[](Canvas& p,Popup& self){
        const Box all{0,0,self.box.w,self.box.h};
        const auto& pal=p.Pal();
        Panel(p,all,11);
        p.Text(8,17,"Appearance",pal.title,Strong);
        for(int i=0;i<ThemeCount;i++){
            const Box t{8+float(i%3)*77.9f,39+float(i/3)*60.3f,70.8f,52.7f};
            const auto& q=Theme(i);
            const bool chosen=p.S().theme==i;
            const float hot=p.Ease(sub(p.Id("tile"),i),p.Hot(t)?1.f:0.f,motion::hover);
            p.Fill(t,mix(q.panel,q.card,.5f*hot),7);
            p.Frame(t,chosen?q.accent:mix(q.cardEdge,q.title,.12f+.2f*hot),7,chosen?1.3f:1);
            p.Fill({t.x+6.9f,t.y+6,8,20.8f},q.chip,2.5f);
            p.Fill({t.x+20.5f,t.y+6,41.1f,8.9f},q.chip,2.5f);
            p.Fill({t.x+20.3f,t.y+20.3f,23.5f,3.6f},q.accent,1.8f);
            if(chosen)p.Symbol(t.x+57.4f,t.y+39.6f,Icon::Check,q.body,9,1.6f);
            if(p.Click(sub(p.Id("pick"),i),t)){
                const ImVec2 m=p.Mouse();
                p.menu->Theme(i,{self.box.x+m.x,self.box.y+m.y});
            }
        }
    });
}

// Frame 3800: 152 x 205 beside the colour, its foot 5 under the colour dot: a field of 142 x 142 inside 6 from the edges,
// the hue bar (5.2 high) and the alpha bar (6) under it, then the colour as text with two buttons (copy, recent).
void OpenPicker(const Canvas& c,ImGuiID id,ImVec2 corner,Color* target){
    OpenPopup(c,id,{corner.x,corner.y,152,205},[target](Canvas& p,Popup& self){
        auto& r=*p.run;
        const auto& pal=p.Pal();
        const Box all{0,0,self.box.w,self.box.h};
        Panel(p,all,10);
        float h,s,v;
        tohsv(*target,h,s,v);
        if(s<.002f||v<.002f)h=r.store.GetFloat(sub(self.id,1),h);
        const Box field{6,6,142,142};
        p.Gradient(field,white,pack(hsv(h,1,1)),7);
        p.Gradient(field,rgb(0,0,0,0),black,7,0,1);
        const Box bar{6,155.8f,142,5.2f},fade{6,168,142,6};
        for(int i=0;i<6;i++){
            const Box part{bar.x+bar.w*float(i)/6,bar.y,bar.w/6+.5f,bar.h};
            p.Gradient(part,pack(hsv(float(i)/6,1,1)),pack(hsv(float(i+1)/6,1,1)),i==0||i==5?2.6f:0);
        }
        for(int i=0;i<24;i++)p.Fill({fade.x+fade.w*float(i)/24,fade.y+(i%2?3.f:0.f),fade.w/24,3},rgb(255,255,255,40));
        p.Gradient(fade,rgb(0,0,0,0),pack(*target),3);
        const ImGuiID fid=sub(self.id,2),bid=sub(self.id,3);
        if(p.Press(field))r.active=fid;
        if(p.Press(bar.Grow(3)))r.active=bid;
        if(!ImGui::IsMouseDown(0)&&(r.active==fid||r.active==bid))r.active=0;
        if(p.live&&ImGui::IsMousePosValid()){
            const auto m=p.Mouse();
            if(r.active==fid){s=unit((m.x-field.x)/field.w);v=1-unit((m.y-field.y)/field.h);}
            if(r.active==bid){h=std::min(unit((m.x-bar.x)/bar.w),.9999f);r.store.SetFloat(sub(self.id,1),h);}
        }
        if(r.active==fid||r.active==bid)*target=hsv(h,s,v,target->a);
        p.Ring(field.x+field.w*s,field.y+field.h*(1-v),4.4f,white,1.6f);
        p.Ring(bar.x+bar.w*h,bar.y+bar.h/2,3.6f,white,1.4f);
        p.Ring(fade.Right()-4,fade.y+fade.h/2,3.6f,white,1.4f);
        const Box hex{6,183,88,20};
        p.Fill(hex,pal.key,6);
        char text[16];
        const ImU32 packed=pack(*target);
        std::snprintf(text,sizeof text,"#%02X%02X%02X",packed&255,(packed>>8)&255,(packed>>16)&255);
        p.Text(hex.x+6,hex.y+10,text,pal.title,Strong,0,10.4f);
        for(int i=0;i<2;i++){
            const Box b{103+24.f*float(i),183,19,20};
            p.Fill(b,pal.key,5);
            p.Symbol(b.Center().x,b.Center().y,i?Icon::Reset:Icon::Grid,pal.dim,9,1.3f);
        }
    });
}

// A list under a control: the entries 24 high, the chosen one on the colour of the tab pills (frame 7400).
void OpenList(const Canvas& c,ImGuiID id,Box under,ImGuiID key,const char* names){
    const auto list=Split(names);
    const Box box{under.x,under.Bottom()+4,under.w,6+24.f*float(list.size())};
    OpenPopup(c,sub(id,9),box,[key,list](Canvas& p,Popup& self){
        const auto& pal=p.Pal();
        Panel(p,{0,0,self.box.w,self.box.h},8);
        const int chosen=int(p.run->store.GetFloat(key,0));
        for(size_t i=0;i<list.size();i++){
            const Box row{3,3+24.f*float(i),self.box.w-6,24};
            const float hot=p.Ease(sub(self.id,int(i)+1),p.Hot(row)?1.f:0.f,motion::hover);
            if(int(i)==chosen||hot>.01f)p.Fill(row,alpha(pal.tabPick,int(i)==chosen?1.f:.6f*hot),6);
            p.Text(row.x+8,row.y+12,list[i].c_str(),int(i)==chosen?pal.tabPickText:pal.entry,Label);
            if(p.Click(sub(self.id,int(i)+20),row)){p.run->store.SetFloat(key,float(i));self.open=false;}
        }
    });
}

// The settings window of a card (frames 6900-7600 for a card of the page, 3040-3560 for a pinned switch): the card
// grows out of its place to 286.7 wide in the middle of the window, its options in rows below a line, the buttons
// Reset, Pin or Unpin and Close at the foot; the menu behind it blurs. Rows from 119.5, 33.5 apart (a slider 53.1).
namespace {
constexpr float modalTime=.25f;
struct Option { const char* label; int kind; float value; const char* text; const char* sub; };
enum { Check, Choice, Range, Bind };
constexpr Option combatOptions[]{{"Display Mode",Choice,0,"Compact|Standard",nullptr},{"Intensity",Range,.6f,"%",nullptr},
    {"Activation Key",Bind,0,"None",nullptr}};
constexpr Option movementOptions[]{{"Only While Moving",Check,1,nullptr,nullptr},{"Pause In Menus",Check,1,nullptr,nullptr},
    {"Activation Mode",Choice,0,"Automatic|Toggle|Hold",nullptr},{"Action Delay",Range,.248f,"ms",nullptr},
    {"Humanized Timing",Check,1,nullptr,"Vary timing between consecutive actions."},{"Activation Key",Bind,0,"None",nullptr}};

float OptionsHeight(const Option* o,int n){
    float y=119.5f;
    for(int i=0;i<n;i++)y+=o[i].kind==Range?53.1f:33.5f;
    return y-33.5f+40.3f+24.8f;
}
}

void OpenSettings(const Canvas& c,const Card& card,ImGuiID id,Box from,int category){
    auto& r=*c.run;
    const bool movement=std::strcmp(card.title,"Movement Speed")==0;
    const Option* options=movement?movementOptions:combatOptions;
    const int count=movement?int(std::size(movementOptions)):int(std::size(combatOptions));
    const float h=OptionsHeight(options,count);
    const Box win=r.lay.win;
    const Box goal{win.Center().x-143.35f,win.Center().y-h/2,286.7f,h};
    auto& p=OpenPopup(c,sub(id,41),goal,[card,id,from,goal,options,count,category](Canvas& p,Popup& self){
        auto& r=*p.run;
        const auto& pal=p.Pal();
        // the card flies from its place to the middle in 0.25 s and back when it closes
        const Box b=Lerp({from.x-goal.x,from.y-goal.y,from.w,from.h},{0,0,goal.w,goal.h},smooth(self.age/modalTime));
        p.Shadow(b,15,26,pal.shadow);
        p.Fill(b,pal.card,15);
        p.Frame(b,pal.cardEdge,15);
        auto q=p;
        q.pos=p.P(b.x,b.y);
        q.dl->PushClipRect(p.P(b.x,b.y),p.P(b.Right(),b.Bottom()),true);
        const float w=b.w;
        q.Text(14,19.5f,card.title,pal.title,Strong);
        const ImGuiID on=sub(id,2);
        const int kept=r.store.GetInt(on,0);
        bool value=kept?kept==1:card.on;
        const bool before=value;
        q.Switch(w-12,18.75f,sub(id,3),value);
        if(value!=before)r.store.SetInt(on,value?1:2);
        if(card.star)q.Symbol(w-12-25-13,18.75f,Icon::Star,card.star==1?pal.star:pal.starOff,12.5f,card.star==1?0.f:1.3f);
        static constexpr const char* names[CategoryCount]{"Combat","Movement","Player","Visuals","Radar","HUD","Render","Misc"};
        const char* name=names[category];
        const Box chip{17.5f,40.7f-7.5f,q.Width(name,Chip)+23.5f,15};
        q.Fill(chip,pal.chip,7.5f);
        q.Symbol(chip.x+7.5f,chip.y+7.5f,SectionIcon(category),value?pal.chipText:pal.dim,8.5f,1.2f);
        q.Text(chip.x+14.5f,chip.y+7.5f,name,value?pal.chipText:pal.dim,Chip);
        std::vector<std::string> lines;
        Wrap(q,card.desc,w-28,4,&lines);
        for(size_t i=0;i<lines.size();i++)q.Text(14,64.6f+12.f*float(i),lines[i].c_str(),pal.body,Desc);
        q.Line(0,93.8f,w,93.8f,pal.line);
        float y=119.5f;
        for(int i=0;i<count;i++){
            const Option& o=options[i];
            const ImGuiID key=sub(id,100+i);
            float v=r.store.GetFloat(key,o.value);
            if(o.sub){
                q.Text(13.5f,y-7.5f,o.label,pal.title,Strong,0,11.2f);
                q.Text(13.5f,y+7.5f,o.sub,pal.body,Desc);
            }else q.Text(13.5f,y,o.label,pal.title,Strong,0,11.2f);
            switch(o.kind){
            case Check:{
                const Box box{w-12.1f-13.3f,y-6.65f,13.3f,13.3f};
                if(q.Click(sub(key,1),box.Grow(4)))v=v>.5f?0.f:1.f;
                if(v>.5f){q.Fill(box,pal.title,3);q.Symbol(box.Center().x,box.Center().y,Icon::Check,pal.card,9,2);}
                else q.Frame(box,pal.dim,3,1.2f);
                break;}
            case Choice:{
                const Box box{151.1f,y-12,123.2f,24};
                const auto list=Split(o.text);
                q.Fill(box,pal.key,7);
                const int k=std::clamp(int(v),0,int(list.size())-1);
                q.Text(box.x+10,y,list[size_t(k)].c_str(),pal.keyText,Label);
                q.Symbol(box.Right()-12,y,Icon::Chevron,pal.dim,9,1.5f);
                if(q.Click(sub(key,1),box))OpenList(q,key,{self.box.x+b.x+box.x,self.box.y+b.y+box.y,box.w,box.h},key,o.text);
                break;}
            case Range:{
                const Box track{13,y+21.5f-2.4f,261.3f,4.8f};
                const ImGuiID drag=sub(key,1);
                if(q.Press(track.Grow(6)))r.active=drag;
                if(r.active==drag){
                    if(!ImGui::IsMouseDown(0))r.active=0;
                    else v=unit((q.Mouse().x-track.x)/track.w);
                }
                char text[16];
                if(std::strcmp(o.text,"ms")==0)std::snprintf(text,sizeof text,"%.0fms",v*500);
                else std::snprintf(text,sizeof text,"%.0f%%",v*100);
                q.Text(273.7f,y,text,pal.title,Label,1);
                q.Fill(track,pal.trackOff,2.4f);
                q.Fill({track.x,track.y,track.w*v,track.h},pal.accent,2.4f);
                q.Disc(track.x+track.w*v,track.y+2.4f,4.5f,mix(pal.title,white,.3f));
                y+=19.6f;
                break;}
            case Bind:{
                const Box gear{247.2f,y-12,27.1f,24},keybox{gear.x-6-45.8f,y-12,45.8f,24};
                q.Fill(keybox,pal.key,7);
                q.Text(keybox.Center().x,y,r.store.GetInt(sub(key,2),0)?"Alt":o.text,pal.keyText,Label,.5f);
                q.Fill(gear,pal.key,7);
                q.Symbol(gear.Center().x,y,Icon::Gear,pal.body,10,1.6f);
                break;}
            }
            r.store.SetFloat(key,v);
            y+=33.5f;
        }
        // the buttons, 83.2 wide and 6 apart, 25.7 high
        const float by=y-33.5f+40.3f;
        auto& list=p.S().pinned;
        const int slot=PinnedIndex(card.title);
        const bool pinned=std::find(list.begin(),list.end(),slot)!=list.end();
        const char* labels[3]{"Reset",pinned?"Unpin":"Pin","Close"};
        for(int i=0;i<3;i++){
            const Box btn{13+89.2f*float(i),by-12.85f,83.2f,25.7f};
            const float hot=q.Ease(sub(id,60+i),q.Hot(btn)?1.f:0.f,motion::hover);
            if(i==2)q.Fill(btn,mix(pal.accent,white,.12f*hot),8);
            else q.Fill(btn,alpha(pal.key,.55f+.45f*hot),8);
            const float tw=q.Width(labels[i],Strong);
            const float x=btn.Center().x-(i<2?(tw+16)/2:tw/2);
            if(i<2)q.Symbol(x+5,by,i?Icon::Star:Icon::Reset,pal.body,10,1.5f);
            q.Text(i<2?x+16:x,by,labels[i],i==2?pal.knob:pal.title,Strong);
            if(q.Click(sub(id,70+i),btn)){
                if(i==0)for(int k=0;k<count;k++)r.store.SetFloat(sub(id,100+k),options[k].value);
                if(i==1&&slot>=0){
                    if(pinned)list.erase(std::find(list.begin(),list.end(),slot));
                    else list.push_back(slot);
                }
                if(i==2)self.open=false;
            }
        }
        q.dl->PopClipRect();
    });
    p.modal=true;
    r.settings=id;
}

void DrawPopups(const Canvas& c){
    auto& r=*c.run;
    // by index: a popup may open another while it is drawn (the deque keeps the others in place)
    for(size_t i=0;i<r.popups.size();i++){
        auto& p=r.popups[i];
        const float most=p.modal?modalTime:.15f;
        if(!r.frozen)p.age=p.open?std::min(p.age+r.dt,most):std::max(p.age-r.dt,0.f);
        if(p.modal){
            // the scene behind the settings window blurs (a renderer that cannot blur darkens it instead)
            const float k=smooth(p.age/modalTime);
            if(c.menu->assets.blur){
                c.dl->AddCallback(c.menu->assets.blur,(void*)&k,sizeof k);
                c.dl->AddCallback(ImDrawCallback_ResetRenderState,nullptr);
            }else c.Fill({-1e4f,-1e4f,2e4f,2e4f},alpha(black,.45f*k));
        }
        Canvas pc=c.At(p.box.x,p.box.y);
        pc.depth=1;
        pc.opacity=p.modal?(p.age>0?c.opacity:0.f):c.opacity*smooth(p.age/.15f);
        pc.live=p.open&&c.live;
        for(size_t j=i+1;pc.live&&j<r.popups.size();++j)
            if(r.popups[j].open)pc.live=false;
        pc.seed=p.id;
        if(p.content&&pc.opacity>0){
            const auto content=p.content;
            content(pc,p);
        }
    }
    if(!r.frozen)r.popups.erase(std::remove_if(r.popups.begin(),r.popups.end(),[](const Popup& p){return !p.open&&p.age<=0;}),r.popups.end());
}
}
