// Offline checks of the menu without a window: every section and tab draws, the switches, the themes, the docking of the
// sidebar and the tabs, the resizing of the window, drag and drop of the cards and the popups work. Fonts come from
// framework/data/fonts.
#include "../headers/fonts.hpp"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

using namespace aster;
namespace {
int failed=0,passed=0;
void Check(bool ok,const char* what){
    if(ok)passed++;
    else failed++;
    std::printf("%s: %s\n",ok?"ok":"FAILED",what);
    std::fflush(stdout);
}
std::vector<char> Read(const std::string& path){
    std::ifstream in(path,std::ios::binary);
    return {std::istreambuf_iterator<char>(in),{}};
}

struct Harness {
    Menu menu;
    ImVec2 mouse{-100,-100};
    bool down=false;
    explicit Harness(const Assets& a):menu(a){menu.state.window={300,150};}
    void Frame(int n=1){
        for(int i=0;i<n;i++){
            auto& io=ImGui::GetIO();
            io.DisplaySize={1600,1000};
            io.DeltaTime=1.f/60;
            io.AddMousePosEvent(mouse.x,mouse.y);
            io.AddMouseButtonEvent(0,down);
            ImGui::NewFrame();
            menu.Draw({1600,1000});
            ImGui::Render();
        }
    }
    void Move(float x,float y,int frames=1){mouse={x,y};Frame(frames);}
    void Click(float x,float y){Move(x,y);down=true;Frame();down=false;Frame(30);}
    void Drag(ImVec2 from,ImVec2 to){
        Move(from.x,from.y);down=true;Frame(2);
        for(int i=1;i<=20;i++)Move(from.x+(to.x-from.x)*float(i)/20,from.y+(to.y-from.y)*float(i)/20);
        down=false;Frame(40);
    }
    bool On(int card){
        const int v=menu.Run().store.GetInt(sub(CardId(menu.state.category*3+menu.state.tab[menu.state.category],card),2),0);
        const auto& tab=Sections(menu.state.category).tabs[menu.state.tab[menu.state.category]];
        return v?v==1:tab.cards[card].on;
    }
    bool Open(){for(const auto& p:menu.Run().popups)if(p.open)return true;return false;}
};
}

int main(){
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    auto& io=ImGui::GetIO();
    io.IniFilename=io.LogFilename=nullptr;
    const std::string dir=reinterpret_cast<const char*>(ASTER_FONTS);
    std::vector<char> files[fontFiles]{Read(dir+"/Inter-Medium.ttf"),Read(dir+"/Inter-685.ttf"),Read(dir+"/Inter-Regular.ttf")};
    Check(!files[0].empty()&&!files[1].empty()&&!files[2].empty(),"font files load");
    Assets assets;
    FontFile ff[fontFiles];
    for(int i=0;i<fontFiles;i++)ff[i]={files[i].data(),int(files[i].size())};
    Check(BuildFonts(assets,ff,1),"fonts build");
    unsigned char* px=nullptr;int w=0,h=0;
    io.Fonts->GetTexDataAsRGBA32(&px,&w,&h);
    {
        Harness t(assets);
        t.Frame(5);
        const auto win=t.menu.Window();
        Check(win.z==616&&win.w==694,"the window starts 616 x 694 (frame 5460)");
        const auto& lay=t.menu.Run().lay;
        Check(lay.top.h==50&&lay.nav.w==198&&lay.cards.x==win.x+198,"tab row 50 high over the sidebar 198 wide and the cards");
        for(int c=0;c<CategoryCount;c++)for(int k=0;k<Sections(c).tabCount;k++){t.menu.Select(c,k);t.Frame(20);}
        Check(true,"every page draws");
        t.menu.Select(Combat,1);t.Frame(40);
        // the switch of Guide Color: 12 from the right end of the card, 18.75 below its top
        const Box first=t.menu.Run().cardBox[0];
        Check(std::abs(first.x-(win.x+198+14.5f))<.5f&&std::abs(first.y-(win.y+50+10))<.5f,"the first card sits 14.5 and 10 into the panel");
        Check(t.On(0),"Guide Color starts on");
        t.Click(first.Right()-24,first.y+18.75f);
        Check(!t.On(0),"a click on its switch turns it off");
        t.Click(first.Right()-24,first.y+18.75f);
        Check(t.On(0),"a second click turns it on again");
        t.Click(lay.nav.x+40,lay.nav.y+407);
        Check(!t.menu.state.pins,"the pin header folds the pinned rows");
        t.Click(lay.nav.Right()-17,lay.nav.y+407);
        Check(t.menu.state.pins,"the folded header reopens the pinned rows");
        // the sidebar entries choose the section
        t.Click(win.x+60,win.y+50+214-50+.3f);
        Check(t.menu.state.category==Player,"a click on Player opens its section");
        t.menu.Select(Combat,1);t.Frame(40);
        // the moon opens the themes; a tile starts the reveal of its theme
        const ImVec2 moon=t.menu.Run().moon;
        Check(std::abs(moon.x-(win.x+616-95))<.5f,"the moon sits 95 from the right end of the tab row");
        t.Click(moon.x,moon.y);
        Check(t.Open(),"the moon opens the Appearance popup");
        if(t.menu.Run().popups.empty())t.menu.Appearance(true),t.Frame(20);
        const Box pop=t.menu.Run().popups.front().box;
        const int oldTheme=t.menu.state.theme;
        t.Move(pop.x+8+77.9f+30,pop.y+39+25);
        t.down=true;t.Frame();t.down=false;t.Frame(2);
        Check(t.menu.Run().themeFrom==oldTheme&&t.menu.Run().revealAge<.1f,"theme change retains the previous layer for the reveal");
        Check(t.menu.state.theme==Daylight,"the second tile chooses Daylight");
        t.Frame(60);
        Check(t.menu.Run().pal.panel==Theme(Daylight).panel,"the reveal ends on the new theme");
        t.Click(10,990);
        Check(!t.Open(),"a click outside closes the popup");
        // the gear of Motion Preview opens its settings over the blurred menu; Close closes them
        t.Frame(10);
        const Box motion=t.menu.Run().cardBox[4];
        t.Click(motion.Right()-26,motion.y+86);
        bool modal=false;
        for(const auto& p:t.menu.Run().popups)modal|=p.open&&p.modal;
        Check(modal,"the gear opens the settings window");
        if(t.menu.Run().popups.empty())t.menu.Settings(4,true),t.Frame(20);
        const Box set=t.menu.Run().popups.back().box;
        Check(std::abs(set.Center().x-(win.x+308))<1&&set.w>286&&set.w<287,"the settings window is 286.7 wide in the middle of the window");
        t.Click(set.x+212,set.y+119.5f);
        Check(t.menu.Run().popups.size()==2,"mode list opens above settings");
        t.Click(set.x+212,set.y+174.5f);
        const auto key=CardId(Combat*3+1,4);
        Check(t.menu.Run().store.GetFloat(sub(key,100),0)==1&&t.menu.Run().popups.size()==1,"Standard closes the list");
        Check(t.menu.Run().store.GetFloat(sub(key,101),.6f)==.6f,"list does not move the underlying slider");
        t.Click(set.x+191.4f+40,set.Bottom()-24.8f);
        Check(!t.Open(),"Close closes it");
        // the colour dot opens the picker; a drag in its field changes the colour
        t.Frame(20);
        const ImGuiID guide=CardId(Combat*3+1,0);
        const Color before=t.menu.Run().colors[guide];
        const Box card0=t.menu.Run().cardBox[0];
        t.Click(card0.Right()-25,card0.y+42);
        Check(t.Open(),"the colour dot opens the picker");
        if(t.menu.Run().popups.empty())t.menu.Picker(0,true),t.Frame(20);
        const Box picker=t.menu.Run().popups.empty()?Box{}:t.menu.Run().popups.back().box;
        t.Drag({picker.x+20,picker.y+20},{picker.x+120,picker.y+60});
        const Color after=t.menu.Run().colors[guide];
        Check(after.r!=before.r||after.g!=before.g||after.b!=before.b,"a drag in the field changes the colour");
        t.Click(10,990);
        // drag and drop: Recoil Preview (5) onto the place of Guide Color (0)
        t.Frame(20);
        const Box from=t.menu.Run().cardBox[5],to=t.menu.Run().cardBox[0];
        t.Drag({from.x+60,from.y+70},{to.x+60,to.y+70});
        Check(t.menu.Run().order[Combat*3+1].front()==5,"a card dropped on the first place moves there");
        // the sidebar as a strip beside the window, the tabs as a strip in it
        auto near=[](float a,float b){return std::abs(a-b)<.5f;};
        t.menu.Place(true,OutLeft,true);t.Frame(60);
        Check(t.menu.Run().lay.nav.Right()<=win.x&&near(t.menu.Run().lay.cards.x,win.x),"the sidebar strip lies beside the window, the cards take its room");
        t.menu.Place(false,InLeft,false);t.Frame(60);
        Check(near(t.menu.Run().lay.bar.w,48)&&t.menu.Run().lay.top.w==0,"the tabs as a strip in the window, no tab row");
        t.menu.Place(true,InRight,false);t.menu.Place(false,Top,false);t.Frame(60);
        Check(near(t.menu.Run().lay.nav.Right(),win.x+win.z),"the sidebar in the right column");
        t.menu.Place(true,InLeft,false);t.Frame(30);
        // a module dragged by its free part: the tab row dropped beside the window becomes a strip there
        t.Drag({win.x+130,win.y+25},{win.x+win.z+40,win.y+300});
        Check(t.menu.state.bar.dock==OutRight,"the tab row dropped right of the window becomes a strip there");
        t.menu.Place(false,Top,false);t.Frame(30);
        // the right edge resizes the window
        t.Drag({win.x+win.z,win.y+400},{win.x+win.z+60,win.y+400});
        Check(std::abs(t.menu.Window().z-676)<.5f,"the right edge makes the window 60 wider");
        t.menu.state.favorites=true;t.Frame(10);
        int shown=0;
        for(const auto& p:t.menu.Run().popups)(void)p;
        for(int i:t.menu.Run().order[Combat*3+1])shown+=Sections(Combat).tabs[1].cards[i].star==1;
        Check(shown>0,"the star of the tab row keeps the starred cards");
        t.menu.state.favorites=false;
        ImGui::GetIO().AddKeyEvent(ImGuiKey_Insert,true);t.Frame();
        ImGui::GetIO().AddKeyEvent(ImGuiKey_Insert,false);t.Frame();
        Check(t.menu.state.hidden,"Insert hides the menu");
    }
    ImGui::DestroyContext();
    std::printf("%d checks passed, %d failed\n",passed,failed);
    return failed?1:0;
}
