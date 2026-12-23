#include "headers/fonts.hpp"
#include "headers/textures.hpp"
#include "tests/replay.hpp"
#include "../thirdparty/imgui/imgui_impl_win32.h"
#include "../thirdparty/imgui/imgui_impl_dx11.h"
#include "data/oni_dx11.hpp"
#include <windows.h>
#include <shellapi.h>
#include <filesystem>
#include <string>
#include <string_view>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND,UINT,WPARAM,LPARAM);
namespace {
using namespace aster;
constexpr int stageW=1920,stageH=1080;  // the replay draws the whole video frame

struct Options {
    std::wstring mode;             // --capture, --replay or --widgets
    std::vector<int> frames;       // --frames 600,960: replaces the list of captured frames
    bool matte=false;              // --matte: the replay without the scene and the window background (tools/loop.py)
    long crop[4]{0,0,stageW,stageH}; // --crop x,y,w,h: the part of the stage the replay writes
};

LRESULT CALLBACK WindowProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
    if(ImGui::GetCurrentContext()&&ImGui_ImplWin32_WndProcHandler(hwnd,msg,wp,lp))return 1;
    if(msg==WM_SYSCOMMAND&&(wp&0xfff0)==SC_KEYMENU)return 0;                  // Alt or F10 alone would stop the loop in an invisible window menu
    if(msg==WM_DESTROY){
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd,msg,wp,lp);
}

std::filesystem::path Root(){
    std::wstring name(32768,L'\0');
    const auto n=GetModuleFileNameW(nullptr,name.data(),static_cast<DWORD>(name.size()));
    if(!n||n>=name.size())return {};
    name.resize(n);
    return std::filesystem::path(name).parent_path().parent_path();
}

// The keys that make sense for showing the hidden window again. Others leave the window where it is.
UINT VirtualKey(ImGuiKey key){
    if(key>=ImGuiKey_F1&&key<=ImGuiKey_F24)return VK_F1+UINT(key-ImGuiKey_F1);
    if(key>=ImGuiKey_A&&key<=ImGuiKey_Z)return 'A'+UINT(key-ImGuiKey_A);
    switch(key){
        case ImGuiKey_Home:return VK_HOME;
        case ImGuiKey_End:return VK_END;
        case ImGuiKey_Insert:return VK_INSERT;
        case ImGuiKey_Delete:return VK_DELETE;
        default:return 0;
    }
}

struct Client {
    HINSTANCE instance;
    dx11::Render render;
    dx11::Textures textures;
    Assets assets;
    float baked=0;
    bool Fonts(float scale){
        if(std::abs(scale-baked)<.002f)return true;
        baked=scale;
        FontFile files[fontFiles];
        for(int i=0;i<fontFiles;i++){
            const auto [data,size]=dx11::Textures::Bytes(instance,101+i);
            files[i]={data,int(size)};
        }
        if(ImGui::GetIO().BackendRendererUserData)ImGui_ImplDX11_InvalidateDeviceObjects();
        return BuildFonts(assets,files,scale);
    }
    // the theme reveal and the blur behind the settings window need the stencil and the shaders of the renderer
    void Effects(){
        if(!render.Effects())return;
        assets.maskWrite=dx11::MaskWrite;
        assets.maskUse=dx11::MaskUse;
        assets.maskEnd=dx11::MaskEnd;
        assets.blur=dx11::BlurBehind;
    }
};

// The Windows arrow as the recording shows it, only for the pictures of the replay: 0.75 of the standard one (frame
// 5460: its white inside is about 8 wide and 12 high).
void Pointer(ImVec2 at){
    static constexpr float k=.75f;                               // tools/track.py
    static constexpr ImVec2 shape[]{{0,0},{0,16.2f*k},{3.7f*k,12.6f*k},{6.2f*k,18.3f*k},{8.4f*k,17.4f*k},{6*k,11.8f*k},{11.1f*k,11.8f*k}};
    auto* dl=ImGui::GetForegroundDrawList();
    ImVec2 p[7];
    for(int i=0;i<7;i++)p[i]={at.x+shape[i].x,at.y+shape[i].y};
    dl->AddConcavePolyFilled(p,7,IM_COL32(250,250,250,255));
    dl->AddPolyline(p,7,IM_COL32(0,0,0,235),ImDrawFlags_Closed,1.f);
}

// Applies the changes of reference/scene.csv that fall on this frame: what the recording sets without a visible click.
void Scene(Menu& menu,int frame,float& fade){
    auto& s=menu.state;
    for(const auto& c:tests::changes){
        if(c.frame!=frame)continue;
        switch(c.what){
            case tests::Window:menu.Window({c.a,c.b,c.c,c.d});break;
            case tests::NavDock:menu.Place(true,int(c.a),c.b>.5f,c.c>.5f,c.d);break;
            case tests::BarDock:menu.Place(false,int(c.a),c.b>.5f);break;
            case tests::Hold:{
                auto& m=c.a>.5f?s.bar:s.nav;
                // c: the place it is carried to, plus one (and d its frames); without: it keeps its distance to the pointer
                if(c.c>0){menu.Carry(c.a>.5f,int(c.b),int(c.c)%10-1,c.c>=10,c.d/60.f);break;}
                const ImVec2 at=tests::Pointer(float(frame)),corner=menu.Corner(c.a>.5f);
                m.grab={corner.x-at.x,corner.y-at.y};
                m.carryAge=-1;
                m.keep=false;
                m.was=int(c.b);m.dock=Held;
                break;}
            case tests::ThemeSet:menu.Theme(int(c.a),{c.b,c.c});break;
            case tests::Page:menu.Select(int(c.a),int(c.b));break;
            case tests::Scroll:s.scroll[int(c.a)]=c.b;break;
            case tests::AppearanceSet:menu.Appearance(c.a>.5f);break;
            case tests::PickerSet:menu.Picker(int(c.a),c.b>.5f);break;
            case tests::SettingsSet:menu.Settings(int(c.a),c.b>.5f);break;
            case tests::SettingsOption:menu.SettingsValue(int(c.a),c.b);break;
            case tests::Move:menu.Move(int(c.a),int(c.b));break;
            case tests::Lift:menu.Lift(int(c.a));break;
            case tests::ClosePopups:menu.ClosePopups();break;
            case tests::Pinned:{
                s.pinned.clear();
                for(float v:{c.a,c.b,c.c,c.d})if(v>=0)s.pinned.push_back(int(v));
                break;}
            case tests::Fade:fade=c.a;break;
            case tests::Favorites:s.favorites=c.a>.5f;break;
            case tests::CardSwitch:menu.Switch(int(c.a),c.b>.5f);break;
            case tests::CardColor:menu.Paint(int(c.a),{c.b,c.c,c.d});break;
            case tests::RowGrown:s.grown=c.a>.5f;break;
            // a: the tabs (1) or the sidebar (0), plus ten times where it sat, plus 100 when its column stays empty;
            // b, c: the corner it is carried to; d: frames
            case tests::HoldAt:menu.CarryTo(int(c.a)%10==1,int(c.a)/10%10,{c.b,c.c},c.d/60.f,c.a>=100);break;
            case tests::PinsShown:s.pins=c.a>.5f;break;
            case tests::CardStar:menu.Star(int(c.a),int(c.b));break;
            default:break;
        }
    }
}

// The camera of the video editor: every vertex and clip rectangle of the frame is scaled and shifted (frames 4560, 7400).
void Camera(float scale,ImVec2 shift){
    if(std::abs(scale-1)<1e-5f&&std::abs(shift.x)<1e-3f&&std::abs(shift.y)<1e-3f)return;
    auto* data=ImGui::GetDrawData();
    for(auto* list:data->CmdLists){
        for(auto& v:list->VtxBuffer)v.pos={v.pos.x*scale+shift.x,v.pos.y*scale+shift.y};
        for(auto& cmd:list->CmdBuffer)
            cmd.ClipRect={cmd.ClipRect.x*scale+shift.x,cmd.ClipRect.y*scale+shift.y,cmd.ClipRect.z*scale+shift.x,cmd.ClipRect.w*scale+shift.y};
    }
}

// Plays the inputs of the reference on the whole video frame over the scene without the window, and writes pictures
// or all frames as raw RGBA to a pipe.
int Preview(Client& client,Menu& menu,const Options& options){
    const bool movie=options.mode==L"--replay";
    const auto root=Root();
    if(root.empty())return 5;
    const auto out=root/L"work"/L"previews";
    std::error_code ec;
    std::filesystem::create_directories(out,ec);
    if(ec)return 5;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> plate,backdrop;
    const bool scene=client.textures.File(client.render,root/L"work"/L"plate.png",plate);
    if(client.textures.File(client.render,root/L"work"/L"backdrop.png",backdrop))
        client.assets.backdrop=menu.assets.backdrop=reinterpret_cast<ImTextureID>(backdrop.Get());
    struct Shot { int n; std::wstring name; };
    std::vector<Shot> shots{{5460,L"combat"},{300,L"light"},{2600,L"strips"},{7400,L"settings"}};
    if(!options.frames.empty()){
        shots.clear();
        for(int n:options.frames)shots.push_back({n,L"frame-"+std::to_wstring(n)});
    }
    int last=0;
    for(const auto& s:shots)last=std::max(last,s.n);
    auto& io=ImGui::GetIO();
    io.DisplaySize={float(stageW),float(stageH)};
    float fade=0;
    for(int frame=0;frame<tests::frames;frame++){
        if(!movie&&frame>last)break;
        const Shot* shot=nullptr;
        for(const auto& s:shots)if(s.n==frame)shot=&s;
        tests::Input(frame);
        Scene(menu,frame,fade);
        ImGui_ImplDX11_NewFrame();
        ImGui::NewFrame();
        if(scene&&!options.matte)ImGui::GetBackgroundDrawList()->AddImage(reinterpret_cast<ImTextureID>(plate.Get()),{0,0},{float(stageW),float(stageH)});
        menu.Draw({float(stageW),float(stageH)});
        if(tests::Shown(frame))Pointer(tests::Pointer(float(frame)));
        if(fade>0)ImGui::GetForegroundDrawList()->AddRectFilled({-stageW,-stageH},{2.f*stageW,2.f*stageH},IM_COL32(0,0,0,int(255*std::min(fade,1.f))));
        ImGui::Render();
        const auto& cam=tests::cameras[std::min(frame,int(std::size(tests::cameras))-1)];
        Camera(cam.scale,{cam.x,cam.y});
        if(!movie&&!shot)continue;
        client.render.Draw(!menu.state.hidden);
        const auto* k=options.crop;
        if(!client.render.Capture(UINT(k[0]),UINT(k[1]),UINT(k[2]),UINT(k[3]),movie?std::filesystem::path{}:out/(shot->name+L".png")))
            return movie?6:7;
    }
    return 0;
}

// the monitor of the pointer without the task bar, and its scale
RECT WorkArea(float& scale){
    POINT p{};
    GetCursorPos(&p);
    const HMONITOR monitor=MonitorFromPoint(p,MONITOR_DEFAULTTOPRIMARY);
    MONITORINFO info{sizeof(info)};
    GetMonitorInfoW(monitor,&info);
    UINT dx=96,dy=96;
    using Fn=HRESULT(WINAPI*)(HMONITOR,int,UINT*,UINT*);
    if(auto* shcore=LoadLibraryW(L"shcore.dll")){
        if(auto get=reinterpret_cast<Fn>(GetProcAddress(shcore,"GetDpiForMonitor")))get(monitor,0,&dx,&dy);
        FreeLibrary(shcore);
    }
    scale=float(dx)/96;
    return info.rcWork;
}

// The window lets the pointer through everywhere except over the menu, its shadow and its popups.
void Region(HWND hwnd,const Menu& menu,float scale,std::vector<RECT>& last){
    std::vector<RECT> parts;
    for(const auto& r:menu.Solid())parts.push_back({LONG(r.x*scale),LONG(r.y*scale),LONG(std::ceil(r.z*scale)),LONG(std::ceil(r.w*scale))});
    if(!parts.empty())parts.front()={parts.front().left-LONG(60*scale),parts.front().top-LONG(60*scale),
        parts.front().right+LONG(60*scale),parts.front().bottom+LONG(60*scale)};    // the shadow is drawn inside the region
    if(parts.size()==last.size()&&std::equal(parts.begin(),parts.end(),last.begin(),[](const RECT& a,const RECT& b){
        return a.left==b.left&&a.top==b.top&&a.right==b.right&&a.bottom==b.bottom;}))return;
    last=parts;
    HRGN region=CreateRectRgn(0,0,0,0);
    for(const auto& r:parts){
        HRGN part=CreateRectRgn(r.left,r.top,r.right,r.bottom);
        CombineRgn(region,region,part,RGN_OR);
        DeleteObject(part);
    }
    if(!SetWindowRgn(hwnd,region,TRUE))DeleteObject(region);
}

int Live(Client& client,Menu& menu,HWND hwnd,const Options& options){
    auto& io=ImGui::GetIO();
    auto& render=client.render;
    bool visible=false,sent=true;                                         // sent: a picture is on its way to the screen
    std::vector<RECT> region;
    float scale=1;
    RECT work=WorkArea(scale);
    SIZE size{work.right-work.left,work.bottom-work.top};
    const auto w=menu.Window();
    menu.state.window={(float(size.cx)/scale-w.z)/2,(float(size.cy)/scale-w.w)/2};
    while(!menu.close){
        if(sent&&!render.Wait())return 2;                                 // would wait a whole second without a new picture
        sent=false;
        MSG msg{};
        while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
            if(msg.message==WM_QUIT)return 0;
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if(IsIconic(hwnd)){WaitMessage();continue;}
        if(!client.Fonts(scale))return 3;
        menu.assets=client.assets;
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();
        if(options.mode==L"--widgets")
            for(int i=0;i<CategoryCount;i++)if(ImGui::IsKeyPressed(ImGuiKey(ImGuiKey_F1+i),false))menu.Select(i);
        menu.Draw({float(size.cx)/scale,float(size.cy)/scale});
        ImGui::Render();
        render.Draw();
        if(!render.Present())return 2;
        sent=true;
        Region(hwnd,menu,scale,region);
        if(!visible)ShowWindow(hwnd,SW_SHOWDEFAULT);                     // as the launcher asks: a test starts it without focus
        visible=true;
        if(menu.state.hidden){
            menu.state.hidden=false;
            io.ClearInputMouse();
            io.ClearInputKeys();
            ShowWindow(hwnd,SW_MINIMIZE);
        }
    }
    return 0;
}

int Run(HINSTANCE instance,const Options& options){
    const bool playback=options.mode==L"--capture"||options.mode==L"--replay";
    ImGui_ImplWin32_EnableDpiAwareness();
    WNDCLASSEXW wc{};
    wc.cbSize=sizeof(wc);
    wc.lpfnWndProc=WindowProc;
    wc.hInstance=instance;
    wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    wc.lpszClassName=L"AsterImGuiPreview";
    if(!RegisterClassExW(&wc))return 1;
    float scale=1;
    const RECT work=WorkArea(scale);
    HWND hwnd=playback?CreateWindowExW(0,wc.lpszClassName,L"Aster",WS_POPUP,0,0,stageW,stageH,nullptr,nullptr,instance,nullptr):
        CreateWindowExW(WS_EX_NOREDIRECTIONBITMAP|WS_EX_APPWINDOW,wc.lpszClassName,L"Aster",WS_POPUP|WS_MINIMIZEBOX|WS_SYSMENU,
            work.left,work.top,work.right-work.left,work.bottom-work.top,nullptr,nullptr,instance,nullptr);
    if(!hwnd)return 1;
    int status=0;
    {
        Client client{instance};
        auto& render=client.render;
        if(!render.Init(hwnd,!playback))return 2;
        oni_profile::Texture profile;
        if(!profile.load(render.device.Get()))return 15;
        if(!client.textures.Init())return 9;
        ImGui::CreateContext();
        auto& io=ImGui::GetIO();
        io.IniFilename=io.LogFilename=nullptr;
        if(!client.Fonts(playback?1:scale))return 3;
        client.Effects();
        if(!ImGui_ImplWin32_Init(hwnd)||!ImGui_ImplDX11_Init(render.device.Get(),render.context.Get()))return 4;
        {
            Menu menu(client.assets);
            menu.Script(playback);
            status=playback?Preview(client,menu,options):Live(client,menu,hwnd,options);
        }
        ImGui_ImplDX11_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();
    }
    if(IsWindow(hwnd))DestroyWindow(hwnd);
    UnregisterClassW(wc.lpszClassName,instance);
    return status;
}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int){
    Options options;
    int count=0;
    if(wchar_t** args=CommandLineToArgvW(GetCommandLineW(),&count)){
        for(int i=1;i<count;i++){
            const std::wstring_view arg=args[i];
            if(arg==L"--capture"||arg==L"--replay"||arg==L"--widgets")options.mode=arg;
            else if(arg==L"--frames"&&i+1<count){
                for(wchar_t* at=args[++i];*at;){
                    wchar_t* end=at;
                    const long n=std::wcstol(at,&end,10);
                    if(end==at||n<0||n>=tests::frames||(*end&&*end!=L','))return 10;
                    options.frames.push_back(int(n));
                    at=*end?end+1:end;
                }
            }else if(arg==L"--matte")options.matte=true;
            else if(arg==L"--crop"&&i+1<count){
                wchar_t* at=args[++i];
                for(int k=0;k<4;k++){
                    wchar_t* end=at;
                    options.crop[k]=std::wcstol(at,&end,10);
                    if(end==at||options.crop[k]<0||(k<3&&*end!=L','))return 10;
                    at=end+(k<3);
                }
                if(options.crop[2]<1||options.crop[3]<1||options.crop[0]+options.crop[2]>stageW||options.crop[1]+options.crop[3]>stageH)return 10;
            }else return 10;                                              // a slip in a script must not open the window
        }
        LocalFree(args);
        if(!options.frames.empty()&&options.mode!=L"--capture")return 10;
        if((options.crop[2]!=stageW||options.crop[3]!=stageH)&&options.mode!=L"--replay")return 10;
        if(options.matte&&options.mode!=L"--replay"&&options.mode!=L"--capture")return 10;
    }
    if(FAILED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED)))return 1;
    const int result=Run(instance,options);
    CoUninitialize();
    return result;
}
