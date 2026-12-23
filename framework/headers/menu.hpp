#pragma once
#include "../../thirdparty/imgui/imgui.h"
#include <array>
#include <memory>
#include <vector>

namespace aster {
// Inter in five roles. Sizes in window units with the meaning Dear ImGui gives them; one unit is one video pixel of the
// reference. Text widths of frame 5460 give the em sizes: entries and tabs 9.6 in Medium (Movement 49 wide), card titles
// 9.9 in the weight 685 (Guide Color 57), descriptions 8.4 in Regular (Tint the alignment guides so they 133), the
// category chip of a card 7.45 (Combat 28).
enum Face : int { Label, Strong, Desc, Chip, FaceCount };
constexpr float faceSize[FaceCount]{11.6f,12.f,10.2f,9.f};

// the entries of the sidebar
enum Category : int { Combat, Movement, Player, Visuals, Radar, Hud, Render, Misc, CategoryCount };

// The nine presets of the Appearance popup, in its order (three rows of three, frame 4560).
enum ThemeId : int { Midnight, Daylight, Navy, Graphite, Rose, Ocean, Indigo, Ember, Moss, ThemeCount };

// Where the sidebar or the tabs sit. InLeft, InRight: a column of the window; OutLeft, OutRight: a strip of their own
// beside the window; Top: the tabs as the row above the cards; Held: under the pointer while they are dragged.
enum Dock : int { InLeft, InRight, OutLeft, OutRight, Top, Held };

struct Color { float r=0,g=0,b=0,a=1; };

struct Assets {
    std::array<ImFont*,FaceCount> fonts{};
    ImTextureID backdrop{};             // the scene blurred, for the glass of the replay; empty: plain glass
    // The theme change uncovers the new theme in a growing circle. A renderer that can mask draws gives three
    // callbacks: start writing the mask, draw only inside it, back to normal. Without them the new theme fades in.
    ImDrawCallback maskWrite=nullptr,maskUse=nullptr,maskEnd=nullptr;
    // The settings window blurs the whole picture behind it: the callback gets the strength (a float 0..1) as its data.
    ImDrawCallback blur=nullptr;
};

// One card of a page: a switch with a title, the category chip, a description and an optional control.
enum Kind : int { Plain, Hex, Key, Slider, List };
struct Card {
    const char* title;
    const char* desc;
    int kind=Plain;
    int star=0;                         // 0 none, 1 a filled star (a favourite), 2 an outlined star
    bool gear=false;                    // a round button with a gear beside the description (opens the settings)
    const char* text=nullptr;           // Key: the key; Hex: the colour as text; List: the entries, '|' between them
    float value=0;                      // Slider: 0..1; List: the chosen entry
    bool on=true;
    Color color{};                      // Hex: the colour of the dot
};
struct Tab { const char* name; int icon; const Card* cards; int count; };
struct Section { const char* name; int icon; int count; const Tab* tabs; int tabCount; int first; };

struct Module {
    int dock=InLeft;
    bool compact=false;                 // the sidebar as a strip of icons (a strip opens to its full width under the pointer),
                                        // the tab row on top as icons only (frames 1060-1157)
    bool tall=false;                    // the sidebar beside the window as tall as it, at its side (frames 1260-1800)
    ImVec2 carryFrom{},carryTo{};       // a replayed drag: the module glides from where it was picked up to its drop place
    float carryAge=-1,carryTime=0;      // seconds into that drag and its length; -1: it follows the pointer
    float outH=0;                       // the open sidebar beside the window: its height after the user dragged its edge
                                        // (frames 1810-2093); 0: the strip's height and 190 more
    int was=InLeft;                     // Held: where it sat before
    bool keep=false;                    // Held: its column stays empty, the drop would put it back (frames 214-247)
    ImVec2 grab{};                      // Held: its corner relative to the pointer
};

struct State {
    int theme=Ocean;
    int category=Combat;
    int tab[CategoryCount]{1,1,1,1,1,1,1,1};  // the tab chosen in each section: the second one in all the reference opens
    float scroll[CategoryCount]{};
    Module nav{InLeft,false},bar{Top,false};
    ImVec2 window{660,150};             // corner of the window on the stage, stage units (frame 5460)
    ImVec2 size{616,694};               // its size: the user resizes it at its edges
    bool grown=true;                    // the window carries the 47 the tab row on top added to it
    std::vector<int> pinned{0,1,2};     // the switches under Pinned controls (indices of PinnedCard)
    bool favorites=false;               // the star of the tab row: only the starred cards (frames 5820-6120)
    bool pins=true;                     // the Pinned controls below the entries (gone in frames 698-881 and from 10165)
    bool hidden=false;                  // the host hides the window while this is set
    ImGuiKey menuKey=ImGuiKey_Insert;
};

struct Runtime;
class Menu {
public:
    State state;
    Assets assets;
    bool close=false;                   // request to the host: leave the program

    explicit Menu(const Assets& assets);
    ~Menu();
    Menu(const Menu&)=delete;
    Menu& operator=(const Menu&)=delete;
    void Draw(ImVec2 stage);            // stage: size of the area the window and its parts may use, in units
    void Select(int category,int tab=-1);
    void Theme(int theme,ImVec2 from);  // the new theme grows from this stage point
    void Place(bool nav,int dock,bool compact,bool tall=false,float outH=0);
    ImVec2 Corner(bool bar)const;       // the corner of the sidebar or the tabs where they are drawn now
    void Carry(bool bar,int was,int target,bool compact,float seconds); // picks it up and moves it to a place by itself
    void CarryTo(bool bar,int was,ImVec2 corner,float seconds,bool keep); // the same to a corner where it stays held   // puts the sidebar or the tabs at a place; the cards make room
    float Scale()const;                 // pixels per unit
    ImVec4 Window()const;               // x, y, w, h of the window on the stage
    void Window(ImVec4 box);            // sets x, y (and w, h when w > 0) for the current place of the tab row
    std::vector<ImVec4> Solid()const;   // stage rectangles (x0,y0,x1,y1) that take the pointer
    // what the replay sets where the reference shows the result of a click
    void Appearance(bool open);         // the popup with the nine themes
    void Picker(int card,bool open);    // the colour picker of a card of the page
    void Settings(int card,bool open);  // the settings window of a card (blurs the menu behind it)
    void SettingsValue(int option,float value); // an option of the open settings window, by its row
    void Move(int card,int position);   // moves a card of the page to another place in its order
    void Lift(int card);                // a card picked up by the pointer (-1: none); it follows the pointer
    void Switch(int card,bool on);
    void Star(int card,int star);       // 1 filled, 2 outlined, 0 the card's own      // the switch of a card of the page
    void Paint(int card,Color color);   // the colour of a colour card of the page
    void Script(bool on);               // the replay drives what the recording does not show by clicks
    void ClosePopups();
    Runtime& Run()const{return *run;}
private:
    std::unique_ptr<Runtime> run;
};
const Section& Sections(int category);
const Card& PinnedCard(int index);      // the switches that can be pinned below the entries of the sidebar
int PinnedCategory(int index);
int PinnedIndex(const char* title);     // -1: the card cannot be pinned
constexpr int pinnedTotal=5;
}
