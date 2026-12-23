#include "../headers/widgets.hpp"
#include <cstring>
#include <vector>

// The pages. Six are read off the reference: Combat > Smooth Aimbot (frame 5460; the lower cards scrolled into view
// 4260 and 6000), Movement > Sprint (5316, 7930), Player > Inventory (5340, 7920), Visuals > World ESP (5390, 7900),
// Radar > Minimap (5400) and Misc > Lineups (7884). The tab names of these sections show in the tab row; the second tab
// is the chosen one in all of them. The lowest cards of the read pages and the other tabs and sections never show in
// the reference: their names and cards are made up after the pattern of the read ones (see NACHBAU.md). The counts
// beside the entries of the sidebar are the reference's (frame 5460).
namespace aster {
namespace {
constexpr Color pink{.8f,.09f,.57f},peach{1.f,.68f,.44f},violet{.61f,.43f,.98f},mint{.36f,.85f,.62f};
using K=Card;

const Card smoothAim[]{
    K{"Guide Color","Tint the alignment guides so they remain visible over both bright and dark scenes in the preview.",Hex,0,false,"#CC1791",0,true,pink},
    K{"Ring Color","Set a separate color for the ring around the selected sample marker to distinguish it from the reticle.",Hex,0,false,"#FFAD70",0,true,peach},
    K{"Preview Shortcut","Assign a shortcut for the reticle preview and use the switch to enable or disable the binding.",Key,0,false,"D"},
    K{"Overlay Shortcut","Assign a separate shortcut for the guides and markers shown over the reticle preview.",Key,0,false,"Alt"},
    K{"Motion Preview","Trace the reticle between sample positions to see where it accelerates, slows down, and settles.",Plain,1,true},
    K{"Recoil Preview","Plot a sample spray pattern so the first shots and later recoil are easy to compare.",Plain,1},
    K{"Bot Filter","Separate player and practice-bot markers so you can focus on the targets you want to review.",Plain,1},
    K{"Smooth Aimbot","Compare a smooth reticle sweep with a direct jump between two fixed markers in the combat preview.",Plain,1,true},
    K{"Target Ring","Draw a ring around the selected sample target so it stands out when several markers overlap.",Plain,1},
    K{"FOV Circle","Draw the selection radius around the reticle so you can see which example markers are inside it.",Plain,1,false,nullptr,0,false},
    K{"Reticle Trail","Leave fading marks along the reticle path so changes in direction are easy to follow.",Slider,0,false,nullptr,.81f},
    K{"Easing Curve","Plot the reticle's speed over time and compare linear motion with a gradual start and finish.",Plain,1,true},
    K{"Aim Point","Preview the reference point at the top, center, or base of a sample marker to compare alignment.",List,0,false,"Top|Center|Base"},
    K{"Target Priority","Rank the sample targets by distance or proximity to the reticle and show the order beside each one.",Plain,2},
    K{"Center Dot","Place a small dot at the center of the reticle so the exact aim point stays visible on busy backgrounds.",Plain,1,true},
    K{"Aim Guide","Draw short guides from the reticle toward the sample point to make horizontal and vertical offsets clear.",Plain,1,true,nullptr,0,false},
    K{"Arc Preview","Draw a curved path between the reticle and a sample point so you can compare it with a straight path.",Plain,1},
    K{"Target Pulse","Animate a brief ring around a newly selected sample so changes in focus catch the eye.",Plain,1,false,nullptr,0,false},
    K{"Aim Reference","Keep a fixed mark at the starting position so the reticle's movement can be judged against it.",Plain,2,false,nullptr,0,false},
    K{"Reticle Scale","Compare reticle sizes at the same camera framing to see how much of a sample each one covers.",Slider,0,false,nullptr,1.23f},
    K{"Reticle Color","Pick the color of the reticle so it stays distinct from the guides and the sample markers.",Plain,0,false,nullptr,0,false},
    K{"Target Brackets","Frame the selected sample target with brackets in the chosen style.",List,0,false,"Outline|Corners|Solid"},
};
const Card inventory[]{
    K{"Buy Presets","Review saved weapon and utility loadouts with their total cost before the next buy round.",Plain,2},
    K{"Kevlar & Helmet","Show equipped Kevlar and helmet status at a glance while checking a sample loadout.",Plain,2,true},
    K{"Inventory HUD","Place a compact inventory panel on screen so selected items and open slots can be seen together.",Plain,2,false,nullptr,0,false},
    K{"Armor Status","Group the equipped armor pieces and their condition values in a single status row.",Plain,2,false,nullptr,0,false},
    K{"Item Durability","Show remaining durability beside the selected item so worn equipment can be spotted quickly.",Plain,2,false,nullptr,0,false},
    K{"Weapon Slots","Preview the active weapon slot alongside your secondary, knife, and grenades.",Plain,2,true},
    K{"Stack Counter","Show how many of each utility item are carried so a full stack is easy to tell apart.",Plain,2},
    K{"Container Labels","Label sample containers with their contents so the right one is found without opening it.",Plain,2},
};
const Card minimap[]{
    K{"Radar","Preview nearby markers on a compact map centered on the sample player's position.",Plain,2,false,nullptr,0,false},
    K{"Map Grid","Draw a grid underneath radar markers so direction and spacing stay readable as the view rotates.",Plain,2,true,nullptr,0,false},
    K{"Player Blips","Use a distinct dot for each sample player so player markers stand out from objects on the map.",Plain,2,false,nullptr,0,false},
    K{"Entity Blips","Mark sample objects with a separate symbol from player blips to keep the radar readable.",Plain,2},
    K{"Range Rings","Draw rings around the radar center to divide the visible area into range bands.",Plain,2,true,nullptr,0,false},
    K{"North Arrow","Mark north at the edge of the radar so orientation stays clear when the view rotates.",Plain,2,false,nullptr,0,false},
};

const Card sprint[]{
    K{"Movement Speed","Compare movement speed with different weapons drawn and see how it changes between walking and running.",Plain,2,true},
    K{"Sprint Status","Distinguish walking from sprinting with a small indicator that changes state beside the preview speed readout.",Plain,2,true,nullptr,0,false},
    K{"Sprint Key","Show the sprint shortcut beside the movement keys so its press and release are visible in the same overlay.",Key,0,false,"None",0,false},
    K{"Speed Meter","Place a numeric speed readout beside the movement state and update it as the sample accelerates or stops.",Plain,2,true},
    K{"Step Counter","Count each sample footstep and keep the total visible while the motion preview is running.",Plain,2,true,nullptr,0,false},
    K{"Movement Trail","Leave a short trail of recent sample positions so the path through turns is easy to follow.",Plain,2},
    K{"Direction Indicator","Use an arrow to show the direction of travel independently of where the sample camera is pointing.",Plain,2,false,nullptr,0,false},
    K{"Turn Indicator","Show a turn cue when the sample heading changes and indicate whether it moved left or right.",Plain,2,false,nullptr,0,false},
    K{"Input Overlay","Highlight pressed movement keys together so diagonal input and quick direction changes are clear.",Plain,2,false,nullptr,0,false},
    K{"Sprint Timer","Start a timer with each sprint sample and display the duration of that sprint beside its status.",Plain,2,false,nullptr,0,false},
    K{"Sprint Badge","Place a compact badge beside the speed readout while the sample is sprinting.",Plain,2},
    K{"Pace Graph","Plot recent speed values so changes of pace over the last seconds are easy to read.",Plain,2},
};
const Card worldEsp[]{
    K{"Grenade ESP","Preview grenade markers with distinct outlines for smoke, flashbang, and Molotov effects.",Plain,2,true},
    K{"Dropped Weapons","Label weapons on the ground by name and distance so pickups are easy to compare.",Plain,2,false,nullptr,0,false},
    K{"Player ESP","Attach a name and distance to each sample player marker so it can be identified in a crowded preview.",Plain,2,true},
    K{"Entity Outline","Trace the visible silhouette of a sample entity to check how well its outline separates from the scene.",Plain,2,true,nullptr,0,false},
    K{"Bounding Boxes","Draw a flat rectangle around each sample object to compare its on-screen position and size.",Plain,2,true},
    K{"Tracers","Connect the overlay to marked entities with thin guide lines so the direction of each marker is clear.",Plain,2,true,nullptr,0,false},
    K{"Name Plates","Place a name above each marker and keep the icon below it so overlapping elements are easy to tell apart.",Plain,2,true},
    K{"Health Bars","Add a health bar beside each sample player label and show how it changes at different health values.",Plain,2},
    K{"World Markers","Mark named locations on the world preview so fixed reference points stand apart from entity labels.",Plain,2,false,nullptr,0,false},
    K{"Distance Labels","Put a distance below each world marker so nearby and distant examples can be compared at a glance.",Plain,2,false,nullptr,0,false},
    K{"Entity Count","Count the marked sample entities and show the total beside the world preview.",Plain,2,false,nullptr,0,false},
    K{"Range Legend","Explain the colours of the distance bands in a small legend beside the preview.",Plain,2,false,nullptr,0,false},
};
const Card lineups[]{
    K{"Lineup Library","Browse saved grenade lineups with a standing position, aim reference, and landing point for each throw.",Plain,1,true},
    K{"Trajectory Grid","Overlay a grid on the practice scene to compare the landing positions of two grenade throws.",Plain,2,true,nullptr,0,false},
    K{"Throw Preview","Preview the path and landing position of a grenade from the selected lineup.",Plain,2,true,nullptr,0,false},
    K{"Surface Highlight","Tint the surface hit by a practice grenade to show exactly where it bounced.",Plain,2,true,nullptr,0,false},
    K{"Throw Counter","Count completed practice throws during the current lineup session.",Plain,2,false,nullptr,0,false},
    K{"Utility Count","Show how many grenades are available and how many have been used in the practice round.",Plain,2,true},
    K{"Aim Reference Guide","Draw a guide from the standing position to a fixed landmark so the same throw can be lined up again.",Plain,2,false,nullptr,0,false},
    K{"Smoke Bounds","Outline the edge of a sample smoke cloud to compare how much of a doorway or lane it covers.",Plain,2,false,nullptr,0,false},
    K{"Coverage Area","Outline the selected practice area so nearby cover and sightlines are easy to identify.",Plain,2},
    K{"Lineup Markers","Label saved throw positions so multiple lineups for the same site are easy to tell apart.",Plain,2,true,nullptr,0,false},
    K{"Lineup Distance","Show the distance from the throw position to the landing point of the selected lineup.",Plain,2,false,nullptr,0,false},
    K{"Throw Origin","Mark where the throw starts so you can repeat it from the same spot.",Plain,2},
};

// made-up pages: six cards after the pattern of the read ones, with the name of the tab in their titles
std::vector<std::vector<Card>> made;
const Card* Made(const char* a,const char* b,const char* c,const char* d){
    made.push_back({K{a,"Preview the sample markers of this page with the switch and compare them in the preview.",Plain,2},
        K{b,"Show the chosen values beside the sample so changes are easy to follow in the preview.",Plain,2,false,nullptr,0,false},
        K{c,"Adjust how strongly the effect shows in the sample scene.",Slider,0,false,nullptr,.6f},
        K{d,"Assign a shortcut for this preview and use the switch to enable or disable the binding.",Key,0,false,"F"},
        K{"Highlight Color","Tint the highlights of this page so they stay visible over bright and dark scenes.",Hex,0,false,"#7B6CF6",0,true,violet},
        K{"Fade Distance","Fade the markers of this page with distance so near ones stand out.",Slider,0,false,nullptr,.45f}});
    return made.back().data();
}

Section sections[CategoryCount];
std::vector<Tab> tabs[CategoryCount];

void Build(){
    using I=Icon;
    made.reserve(32);
    tabs[Combat]={{"Triggerbot",int(I::Funnel),Made("Trigger Delay","Burst Window","Reaction Time","Trigger Key"),6},
        {"Smooth Aimbot",int(I::Swirl),smoothAim,int(std::size(smoothAim))},
        {"Silent Aimbot",int(I::Signal),Made("Silent Field","Hit Markers","Field Size","Silent Key"),6}};
    tabs[Movement]={{"Mobility",int(I::Plane),Made("Strafe Preview","Speed Readout","Turn Rate","Strafe Key"),6},
        {"Sprint",int(I::Comet),sprint,int(std::size(sprint))}};
    tabs[Player]={{"Player HUD",int(I::Face),Made("Health Bar","Name Tags","Bar Width","HUD Key"),6},
        {"Inventory",int(I::Grid),inventory,int(std::size(inventory))}};
    tabs[Visuals]={{"Camera",int(I::Face),Made("Camera Preview","Camera Labels","Field of View","Camera Key"),6},
        {"World ESP",int(I::Ghost),worldEsp,int(std::size(worldEsp))}};
    tabs[Radar]={{"Waypoints",int(I::Swirl),Made("Waypoint Path","Waypoint Labels","Path Width","Waypoint Key"),6},
        {"Minimap",int(I::Radar),minimap,int(std::size(minimap))}};
    tabs[Hud]={{"Widgets",int(I::Grid),Made("Clock Widget","Speed Widget","Widget Scale","Widget Key"),6},
        {"Alerts",int(I::Bell),Made("Round Alerts","Bomb Alerts","Alert Volume","Alert Key"),6}};
    tabs[Render]={{"World",int(I::Palette),Made("Night Mode","Fog Removal","Brightness","World Key"),6},
        {"Effects",int(I::Swirl),Made("Flash Dimmer","Smoke Outline","Effect Opacity","Effect Key"),6}};
    tabs[Misc]={{"Utility",int(I::Gear),Made("Auto Accept","Rank Reveal","Menu Scale","Menu Key"),6},
        {"Lineups",int(I::Grid),lineups,int(std::size(lineups))}};
    static constexpr const char* names[CategoryCount]{"Combat","Movement","Player","Visuals","Radar","HUD","Render","Misc"};
    static constexpr int counts[CategoryCount]{60,35,39,38,28,36,31,35};
    for(int i=0;i<CategoryCount;i++)sections[i]={names[i],int(SectionIcon(i)),counts[i],tabs[i].data(),int(tabs[i].size()),1};
}
}

const Section& Sections(int category){
    static const bool built=(Build(),true);
    (void)built;
    return sections[std::clamp(category,0,CategoryCount-1)];
}
// The switches the reference pins below the entries: Buy Presets, Motion Preview and Smooth Aimbot (frame 5460), Movement
// Speed above them (3000, unpinned at 3480), Aim Guide (pinned at 7240).
const Card movementSpeed{"Movement Speed","Compare movement speed with different weapons drawn and see how it changes between walking and running.",
    Plain,2,true};
const Card& PinnedCard(int index){
    switch(std::clamp(index,0,pinnedTotal-1)){
    case 0:return inventory[0];
    case 1:return smoothAim[4];
    case 2:return smoothAim[7];
    case 3:return smoothAim[15];
    default:return movementSpeed;
    }
}
int PinnedCategory(int index){
    static constexpr int categories[pinnedTotal]{Player,Combat,Combat,Combat,Movement};
    return categories[std::clamp(index,0,pinnedTotal-1)];
}
int PinnedIndex(const char* title){
    for(int i=0;i<pinnedTotal;i++)if(std::strcmp(PinnedCard(i).title,title)==0)return i;
    return -1;
}
}
