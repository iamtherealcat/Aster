#include "../headers/widgets.hpp"

// The cards of a page (frame 5460, narrow cards of 187.5; frames 8500 and 4260, wide cards of 286.5). Measured from the
// card corner: the title at (14, 21), the switch ends 12 from the right edge with its middle at 18.75, the category
// chip at (17.5, 34.5) 15 high, the description from 61.5 in lines of 11.5, the gear button (a rounded square of 22)
// centred under the switch at (w - 24.5, 86), in a wide card at 63.5 (frames 300, 1850). A card is 64.5 high plus 11.5
// a line of description. A narrow card puts its control (key, colour, slider, list) on the line
// of the chip, a wide one between the title and the switch.
namespace aster {
namespace {
constexpr float pad=14,titleY=21,switchY=18.75f,chipY=42,lineY=61.5f,lineH=11.5f,baseH=64.5f,gearY=86,gearWideY=63.5f;
constexpr float gearX=24.5f,gearBox=22;
constexpr float wideCard=240;           // from this width the control moves up beside the title
constexpr int mostLines=4;

const char* CategoryName(int category){
    static constexpr const char* names[CategoryCount]{"Combat","Movement","Player","Visuals","Radar","HUD","Render","Misc"};
    return names[std::clamp(category,0,CategoryCount-1)];
}
// what the description leaves free at the right: frame 5460 wraps the cards with a gear before 127.9 of text, the
// others before 161.4 (cards 187.5 wide)
float TextWidth(const Card& card){return card.gear?63.f:28.f;}
// a light card (Daylight) has white gear buttons with a dark cog (frame 300); a dark one takes the colour of its fields
// with a light cog (frame 5460)
bool Light(const Palette& p){
    const ImU32 v=p.card;
    return .299f*float(v&255)+.587f*float((v>>8)&255)+.114f*float((v>>16)&255)>128;
}
// the cog of the gear buttons: a thick ring with eight short teeth, some 8.5 across with a hole of 3.3 (frames 300, 5460)
void Cog(const Canvas& c,float x,float y,ImU32 color){
    c.Ring(x,y,2.7f,color,2.3f);
    for(int i=0;i<8;i++){
        const float a=IM_PI/4*float(i),cs=std::cos(a),sn=std::sin(a);
        c.Line(x+3.4f*cs,y+3.4f*sn,x+4.6f*cs,y+4.6f*sn,color,1.5f);
    }
}
}

int StarOf(const Canvas& c,const Card& card,ImGuiID id){
    const int kept=c.run->store.GetInt(sub(id,20),0);
    return kept?kept:card.star;
}

int Wrap(const Canvas& c,const char* text,float width,int most,std::vector<std::string>* lines){
    if(lines)lines->clear();
    if(!text||!*text)return 0;
    std::vector<std::string> out;
    std::string line,word;
    const char* p=text;
    bool cut=false;
    auto fits=[&](const std::string& s){return c.Width(s.c_str(),Desc)<=width;};
    while(*p){
        const char* e=p;
        while(*e&&*e!=' ')e++;
        word.assign(p,e);
        const std::string next=line.empty()?word:line+" "+word;
        if(!line.empty()&&!fits(next)){
            out.push_back(line);
            line=word;
            if(int(out.size())==most){cut=true;break;}
        }else line=next;
        p=*e?e+1:e;
    }
    if(!cut&&!line.empty())out.push_back(line);
    if(cut){
        // the last line that fits gets the rest cut off with an ellipsis (frame 640: "it accelerates, slows...")
        auto& last=out.back();
        std::string rest=last+" "+line;
        while(!rest.empty()&&!fits(rest+"..."))rest.pop_back();
        while(!rest.empty()&&rest.back()==' ')rest.pop_back();
        last=rest+"...";
    }
    if(lines)*lines=out;
    return int(out.size());
}

float CardHeight(const Canvas& c,const Card& card,float width){
    return baseH+lineH*float(Wrap(c,card.desc,width-TextWidth(card),mostLines,nullptr));
}

void DrawCard(const Canvas& c,const Card& card,ImGuiID id,Box b,int category){
    const auto& p=c.Pal();
    const bool light=(p.title&255)<100;
    const float hover=c.Ease(sub(id,91),c.Hot(b)?1.f:0.f,16);
    if(light)c.Shadow(b,15,9+4*hover,alpha(black,.042f+.035f*hover));
    const auto face=mix(p.card,white,hover*(light?.055f:.022f));
    c.Fill(b,alpha(face,(light?.985f:.72f)+(light?.015f:.05f)*hover),15);
    c.Frame(b,mix(p.cardEdge,alpha(p.accent,.35f),hover*.48f),15);
    // the state of the switch lives in the store: 1 on, 2 off (0: not set yet, the card's own value)
    const int kept=c.run->store.GetInt(sub(id,2),0);
    bool value=kept?kept==1:card.on;
    const float right=b.Right()-12;
    c.Text(b.x+pad,b.y+titleY,card.title,p.title,Strong);
    const bool before=value;
    c.Switch(right,b.y+switchY,sub(id,3),value);
    if(value!=before)c.run->store.SetInt(sub(id,2),value?1:2);
    const bool wide=b.w>=wideCard;
    float at=right-25-9;                                    // the right end of what stands left of the switch
    // the star: the card's own, or the one the store keeps (the takes recorded after Target Ring and FOV Circle lost
    // theirs, frames 300, 760, 6700, 8300, 9960)
    const int star=StarOf(c,card,id);
    if(star){
        const bool filled=star==1;
        c.Symbol(at-4,b.y+switchY,Icon::Star,filled?p.star:p.starOff,12.5f,filled?0.f:1.3f);
        if(c.Click(sub(id,21),{at-13,b.y+switchY-9,18,18}))
            c.run->store.SetInt(sub(id,20),filled?2:1);
        at-=21;
    }
    // the category chip: the glove and the name in the accent while the switch is on, grey while it is off
    const char* name=CategoryName(category);
    const float cw=c.Width(name,Chip)+23.5f;
    const Box chip{b.x+17.5f,b.y+chipY-7.5f,cw,15};
    c.Fill(chip,p.chip,7.5f);
    const ImU32 ink=value?p.chipText:p.dim;
    c.Symbol(chip.x+7.5f,chip.y+7.5f,SectionIcon(category),ink,8.5f,1.2f);
    c.Text(chip.x+14.5f,chip.y+7.5f,name,ink,Chip);
    // the control: beside the title in a wide card, at the end of the chip line in a narrow one
    const float cy=wide?b.y+switchY:b.y+chipY;
    float end=wide?at:b.Right()-pad;
    switch(card.kind){
    case Hex:{
        // the colour lives in the runtime once the picker changed it; the text follows it
        auto found=c.run->colors.find(id);
        Color& color=found!=c.run->colors.end()?found->second:(c.run->colors[id]=card.color);
        const ImU32 packed=pack(color);
        char text[16];
        std::snprintf(text,sizeof text,"#%02X%02X%02X",packed&255,(packed>>8)&255,(packed>>16)&255);
        const float tw=c.Width(text,Label,11.1f);
        // a wide card's well is 88.75 wide with the text 6.25 in and the dot 11.5 from its end (frame 300)
        const float ww=wide?std::max(88.75f,tw+31):tw+31;
        const Box well{end-ww,cy-9.5f,ww,19};
        c.Fill(well,p.key,6);
        c.Text(well.x+(wide?6.25f:8.f),cy,text,p.body,Label,0,11.1f);
        const ImVec2 dot{well.Right()-(wide?11.5f:11.f),cy};
        c.run->store.SetFloat(sub(id,30),dot.x);
        c.run->store.SetFloat(sub(id,31),dot.y);
        c.Disc(dot.x,dot.y,5.2f,packed);
        // the dot opens the picker beside it, its foot 5 under the dot (frame 3800)
        if(c.Click(sub(id,5),{dot.x-8,dot.y-8,16,16}))OpenPicker(c,sub(id,6),{dot.x+12,dot.y+5-205},&color);
        break;}
    case Key:{
        // the gear beside the key in the colour of the fields, its cog in the key's ink (frames 300, 5460)
        const Box gear{end-20,cy-9.5f,20,19};
        c.Fill(gear,p.key,6);
        Cog(c,gear.Center().x,cy,Light(p)?p.keyText:mix(p.body,p.keyText,.4f));
        const float tw=c.Width(card.text,Label);
        const float kw=wide?std::max(29.f,tw+18):std::max(23.5f,tw+16);    // frame 300: 29 round "D", 35 round "Alt"
        const Box key{gear.x-6-kw,cy-9.5f,kw,19};
        c.Fill(key,p.key,6);
        c.Text(key.Center().x,cy,card.text,p.keyText,Label,.5f);
        break;}
    case Slider:{
        char text[16];
        std::snprintf(text,sizeof text,"%.0f%%",card.value*100);
        const float tw=c.Width(text,Label);
        c.Text(end,cy,text,p.title,Label,1);
        // 16 before the value a track of 81.5 (wide card, frame 300) or 59.5 (narrow, frames 5460, 9960), filled in the
        // accent up to the knob, which keeps 4 from the track's ends: 81 % stands at 81 % of the way
        const float x1=end-tw-16,x0=x1-(wide?81.5f:59.5f);
        const float t=std::clamp(card.value,0.f,1.f),knob=x0+4+(x1-x0-8)*t;
        c.Fill({x0,cy-1.5f,x1-x0,3},p.trackOff,1.5f);
        c.Fill({x0,cy-1.5f,knob-x0,3},mix(p.accent,p.title,.15f),1.5f);
        c.Disc(knob,cy,3.3f,Light(p)?p.knob:p.title);
        break;}
    case List:{
        const char* e=card.text;
        std::string first;
        for(int i=0,k=int(c.run->store.GetFloat(sub(id,9),card.value));*e;i++){
            const char* s=e;
            while(*e&&*e!='|')e++;
            if(i==k){first.assign(s,e);break;}
            if(*e)e++;
        }
        // 76 wide with the entry 10 in; in a wide card 106 with the entry 7.5 in (frame 300)
        const float lw=wide?106.f:76.f;
        const Box box{end-lw,cy-9.5f,lw,19};
        c.Fill(box,p.key,6);
        c.Text(box.x+(wide?7.5f:10.f),cy,first.c_str(),p.keyText,Label);
        c.Symbol(box.Right()-11,cy,Icon::Chevron,p.dim,9,1.5f);
        if(c.Click(sub(id,7),box))OpenList(c,sub(id,8),box,sub(id,9),card.text);
        break;}
    default:break;
    }
    std::vector<std::string> lines;
    Wrap(c,card.desc,b.w-TextWidth(card),mostLines,&lines);
    for(size_t i=0;i<lines.size();i++)c.Text(b.x+pad,b.y+lineY+lineH*float(i),lines[i].c_str(),p.body,Desc);
    if(card.gear){
        const float gx=b.Right()-gearX,gy=b.y+(wide?gearWideY:gearY);
        const Box gb{gx-gearBox/2,gy-gearBox/2,gearBox,gearBox};
        const bool light=Light(p);
        const float hot=c.Ease(sub(id,13),c.Hot(gb)?1.f:0.f,motion::hover);
        c.Fill(gb,mix(light?rgb(251,252,255):p.key,p.pick,hot),6);
        Cog(c,gx,gy,light?rgb(24,25,33):rgb(230,229,229));
        if(c.Click(sub(id,14),gb))OpenSettings(c,card,id,b,category);
    }
}
}
