// ============================================================
//  CHRYSALIS: THE THINNING WORLD
//  2D stealth/investigation game  |  SDL2 + SDL2_ttf
//
//  Controls:
//    WASD       - Move
//    SHIFT      - Sprint (increases noise)
//    CTRL       - Crouch (reduces detection)
//    E          - Interact / pick up
//    TAB / J    - Journal (collected documents)
//    ESC        - Pause / back
//
//  Goal: Collect 8 intel documents across 3 zones,
//        reach the ANIMUS coordinates terminal.
// ============================================================

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <cmath>
#include <algorithm>
#include <functional>

// ─── Constants ───────────────────────────────────────────────
static const int SCR_W = 1024;
static const int SCR_H = 768;
static const int HUD_H = 90;
static const int GAME_H = SCR_H - HUD_H;
static const int TS = 24; // tile size in pixels
static const int MAP_W = 60;
static const int MAP_H = 36;
static const float FONT_PATH_BUF = 256;

static const char *FONT_PATH = "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf";

// ─── SDL colour helper ────────────────────────────────────────
struct Col
{
    Uint8 r, g, b, a = 255;
};
static void setCol(SDL_Renderer *r, Col c)
{
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
}
static void fillRect(SDL_Renderer *r, int x, int y, int w, int h, Col c)
{
    setCol(r, c);
    SDL_Rect rect{x, y, w, h};
    SDL_RenderFillRect(r, &rect);
}
static void drawRect(SDL_Renderer *r, int x, int y, int w, int h, Col c)
{
    setCol(r, c);
    SDL_Rect rect{x, y, w, h};
    SDL_RenderDrawRect(r, &rect);
}

// ─── Colour palette ──────────────────────────────────────────
namespace P
{
    Col BLACK{8, 8, 10};
    Col DARKGRAY{28, 28, 33};
    Col GRAY{72, 70, 80};
    Col MIDGRAY{105, 103, 112};
    Col LIGHTGRAY{180, 178, 170};
    Col WHITE{235, 230, 220};
    Col CREAM{245, 240, 215};
    Col RED{210, 45, 45};
    Col DARKRED{120, 18, 18};
    Col AMBER{210, 145, 25};
    Col YELLOW{245, 210, 55};
    Col GREEN{40, 175, 70};
    Col DARKGREEN{18, 90, 35};
    Col DKGREEN2{12, 60, 22};
    Col BLUE{45, 125, 205};
    Col DARKBLUE{18, 52, 115};
    Col TEAL{25, 160, 148};
    Col PURPLE{115, 55, 175};
    Col BROWN{110, 75, 40};
    Col DARKBROWN{70, 45, 22};
    Col CONCRETE{100, 98, 108};
    Col DARKCONC{62, 60, 70};
    Col ASPHALT{42, 40, 48};
    Col SNOW{230, 228, 235};
    Col SNOWDARK{190, 188, 200};
    Col WATER{35, 90, 175};
    Col WATERDK{22, 65, 135};
    Col GRASS{38, 118, 48};
    Col GRASSDK{25, 82, 32};
    Col TERMINAL{30, 220, 180};
    Col TERMDK{15, 120, 100};
    Col DANGER{220, 25, 25};
    Col CAUTION{200, 140, 0};
    Col SAFE{30, 190, 80};
    Col DOCGOLD{215, 175, 40};
    Col EXITGLOW{180, 220, 50};
    Col RUBBLEBR{130, 100, 65};
}

// ─── Tile definitions ─────────────────────────────────────────
enum TileType : char
{
    T_FLOOR = ' ',
    T_WALL = '#',
    T_GRASS = '.',
    T_ROAD = '=',
    T_SIDE = ',',
    T_WATER = '~',
    T_TREE = 'T',
    T_RUBBLE = 'R',
    T_SNOW = 's',
    T_ROCK = '^',
    T_CARPET = '+',
    T_DOOR = 'D',
    T_TERM = 'c',
    T_SHELF = 'b',
    T_FENCE = 'f',
    T_EXIT = 'X',
    T_DARK = 'd',
    T_WINDOW = 'w',
    T_SNOW2 = 'S',
    T_GRASS2 = 'g',
    T_ROAD2 = 'r',
    T_DESK = 'k',
    T_BED = 'e',
    T_BARREL = 'o',
    T_GRAVEL = 'v',
    T_HOLE = 'h',
};
static bool tileBlocks(char t)
{
    static const std::string BLOCKING = "#TRf^bkoe";
    return BLOCKING.find(t) != std::string::npos;
}
static Col tileColor(char t, bool lit = true)
{
    float dim = lit ? 1.0f : 0.55f;
    auto d = [&](Col c) -> Col
    {
        return {(Uint8)(c.r * dim), (Uint8)(c.g * dim), (Uint8)(c.b * dim)};
    };
    switch (t)
    {
    case T_FLOOR:
        return d(P::CONCRETE);
    case T_CARPET:
        return d({95, 70, 55});
    case T_WALL:
        return d(P::DARKCONC);
    case T_GRASS:
        return d(P::GRASS);
    case T_GRASS2:
        return d(P::GRASSDK);
    case T_ROAD:
    case T_ROAD2:
        return d(P::ASPHALT);
    case T_SIDE:
        return d(P::MIDGRAY);
    case T_WATER:
        return d(P::WATER);
    case T_TREE:
        return d(P::DKGREEN2);
    case T_RUBBLE:
        return d(P::RUBBLEBR);
    case T_SNOW:
    case T_SNOW2:
        return d(P::SNOW);
    case T_ROCK:
        return d({55, 50, 60});
    case T_DOOR:
        return d(P::BROWN);
    case T_TERM:
        return d(P::TERMDK);
    case T_SHELF:
    case T_DESK:
    case T_BARREL:
        return d(P::DARKBROWN);
    case T_FENCE:
        return d(P::GRAY);
    case T_EXIT:
        return d({60, 90, 30});
    case T_DARK:
        return d(P::DARKGRAY);
    case T_WINDOW:
        return d({60, 80, 120});
    case T_GRAVEL:
        return d({90, 85, 82});
    case T_HOLE:
        return d(P::BLACK);
    case T_BED:
        return d({120, 100, 140});
    default:
        return d(P::CONCRETE);
    }
}

// ─── Map data (3 zones, 60×36 each) ──────────────────────────
// Using fixed-width strings (exactly MAP_W = 60 chars per row)

// Zone 0: LAUSANNE DISTRICT  (player starts bottom-left of Bureau 9)
static const std::vector<std::string> MAP0 = {
    /*00*/ "============================X===============================",
    /*01*/ ",,,,,,,,,,,,,,,,,,,,,,,,,,,=,=,,,,,,,,,,,,,,,,,,,,,,,,,,,,,",
    /*02*/ ",,,,,,,,,,,,,,,,,,,,,,,,,,,=,=,,,,,,,,,,,,,,,,,,,,,,,,,,,,,",
    /*03*/ "#################,,,,,,,,,,=,=,,,,,,#######################,",
    /*04*/ "#+++++++++++++++#,,,,,,,,,,=,=,,,,,,#wwwwwwwwwwwwwwwwwwwww#,",
    /*05*/ "#+++++++++++++++#,,,,T,,,,,=,=,,,,,D#       V E N N       #,",
    /*06*/ "#++++++BUREAU 9+D,,,,,,,,,,,=,,,,,,=#       TOWER         #,",
    /*07*/ "#+++++++++++++++#,,,,T,,,,,=,=,,,,,,#                     #,",
    /*08*/ "#+++k+++++++++++#,,,,,,,,,,=,=,,,,,,#     +++++++++++++   #,",
    /*09*/ "#+++++++++++++++D,,,,,,,,,,,=,,,,,,,,#     +c+++++++++++   #,",
    /*10*/ "#b++++++++++++++#,,,,T,,,,,=,=,,,,,,#     +++++++++++++   #,",
    /*11*/ "#####D##########,,,,,,,,,,=,=,,,,,,D#                     #,",
    /*12*/ ",,,,,D,,,,,,,,,,,,,,,,,,,,,=,=,,,,,,,#######################,",
    /*13*/ ",,,,,,,,,,,,,,,,,,,,,,,,,,,,=,=,,,,,,,,,,,,,,,,,,,,,,,,,,,,",
    /*14*/ "======================================================,,,,,",
    /*15*/ "======================================================,,,,,",
    /*16*/ ",,,,,,,,,,,,,,,,,,,,,,,,,,,,=,=,,,,,,,,,,,,,,,,,,,,,,,,,,,,",
    /*17*/ ",,,,TTT,,,,,,,,,,,,,,,,,,,,,=,=,,,,####################,,,,",
    /*18*/ ",,,,T.T,,,,,,,,,,,,,,,,,,,,,=,=,,,,#++++++++++++++++++#,,,,",
    /*19*/ ",,,,TTT,,,,,,,,,,,,,,,,,,,,,=,=,,,,#++++k+++++++++++++#,,,,",
    /*20*/ ",,,,,,,,,T,,T,,,,,,,,,,,,,,,=,=,,,,#++++++++++++++++++#,,,,",
    /*21*/ ",,,,,,,,,,,,,,,,,,,,,,,,,,,,,=,,,,,D++++++++++++++++++#,,,,",
    /*22*/ ",,,,,,,,,,,,,,,,,,,,,,,,,,,,=,=,,,,#++++++b++++++++++b#,,,,",
    /*23*/ ",,,,,##########,,,,,,,,,,,,=,=,,,,####################,,,,",
    /*24*/ ",,,,,#++++++++#,,,,,,,,,,,,=,=,,,,,,,,,,,,,,,,,,,,,,,,,,,,,",
    /*25*/ ",,,,,D++++++++#,,,,,,,,,,,,=,=,,,,,,,,,,,,,,,,,,,,,,,,,,,,,",
    /*26*/ ",,,,,#++k+++++#,,,,T,,,,,,,,=,=,,,,,,,,,,,,,,,,,,,,,,,,,,,,",
    /*27*/ ",,,,,#++++++++#,,,,,,,,,,,,=,=,,,,,,,,,,,,,,,,,,,,,,,,,,,,,",
    /*28*/ ",,,,,##########,,,,,,,,,,,,=,=,,,,,,,,,,,,,,,,,,,,,,,,,,,,,",
    /*29*/ ",,,,,,,,,,,,,,,,,,,,,,,,,,,=,=,,,,,,,,,,,,,,,,,,,,,,,,,,,,,",
    /*30*/ ",,,,,,,,,,,,,,,,TTT,,,,,,,,,=,=,,,,,,,,,,,,,,,,,,,,,,,,,,,,",
    /*31*/ ",,,,,,,,,,,,,,,T.T.,,,,,,,,=,=,,,,,,,,,,,,,,,,,,,,,,,,,,,,,",
    /*32*/ ",,,,,,,,,,,,,,,.....,,,,,,,,=,=,,,,,,,,,,,,,,,,,,,,,,,,,,,,",
    /*33*/ ",,,,,,,,,,,,,,,T.T.,,,,,,,,=,=,,,,,,,,,,,,,,,,,,,,,,,,,,,,,",
    /*34*/ ",,,,,,,,,,,,,,,TTT,,,,,,,,,=,=,,,,,,,,,,,,,,,,,,,,,,,,,,,,,",
    /*35*/ "############################################################",
};

// Zone 1: VARENHOLM (abandoned town, Lethe incident site)
static const std::vector<std::string> MAP1 = {
    /*00*/ "============================X===============================",
    /*01*/ "RRRRRggggggggggggggggggggggg=gggggggggggggggggggggggRRRRRRR",
    /*02*/ "RRgggggggggggggggggggggggggg=ggggggggggggggggggggggggggggRR",
    /*03*/ "RRgg###########ggggggggggggg=ggg##############gggggggggggRR",
    /*04*/ "RRgg#++++++++R+#ggggggggggg=ggg#wwwwwwwwwwwww#gggggggggRR",
    /*05*/ "RRgg#R+++R++++++#ggggggg,,,,=,,,,#w           #gggggggggRR",
    /*06*/ "RRgggD++++++++R+#ggg,,,,,,,,=,,,,D  CLINIC    #gggggggggRR",
    /*07*/ "RRgg#+++++R++++R#ggg,,,,,,,,=,,,,#             #ggggggggRR",
    /*08*/ "RRgg###########ggg,,,,,T,,,,=,,,,#    +b+b+    #ggggggggRR",
    /*09*/ "RRggggggggggggggg,,,,,,,,,,,=,,,,D    c  b     #ggggggggRR",
    /*10*/ "RRggggggggggggggg,T,,,,,,,,,=,,,,,###############ggggggggRR",
    /*11*/ "RRggg############,,,,,,,,,,,=,,,,,,,,,,,,,,,,,,,,,,gggggRR",
    /*12*/ "RRggg#+++++++++R#,,,T,,,,,,=,,,,,T,,T,,,,,T,,,,,,,gggggRR",
    /*13*/ "RRggg#R+++++++R+D,,,,,,,,,,,=,,,,,,,,,,,,,,,,,,,,gggggggRR",
    /*14*/ "RRggg#+++++++++R#,,,,,,,,,,=,,,T,,,,,,,,,T,,,,,,,,gggggRR",
    /*15*/ "RRggg#####D######,,,,,,,,,,,=,,,,,,,,,,,,,,,,,,,,gggggggRR",
    /*16*/ "RRggggggggggggggg,,,,,,,,,,,=,,,,,,,,,,,,,,,,,,,,gggggggRR",
    /*17*/ "RRggg====g=====gg,,,,,,,,,,=,,,####################,ggggRR",
    /*18*/ "RRggg====g=====gg,,,,,,,,,,=,,,#R+++RR+++++++++R+R#,ggggRR",
    /*19*/ "RRggg====g=====gg,,,,,T,,,,=,,,D++++++++bbb+++++++#,ggggRR",
    /*20*/ "RRggggggggggggggg,,,,,,,,,,=,,,#++++++c++++++++++R#,ggggRR",
    /*21*/ "RRggggggggggggggg,,,,,,,,,,=,,,####################,ggggRR",
    /*22*/ "RRggg######ggggggg,,T,,,,,,=,,,,,,,,,,,,,,,,,,,,,,,gggggRR",
    /*23*/ "RRggg#e++++#ggggggg,,,,,,,,,=,,,,,,,,,,,,,,,,,,,,,,gggggRR",
    /*24*/ "RRggg#++++b#ggggggg,,,T,,,,=,,,,,T,,,,,,,,,,,T,,,,gggggRR",
    /*25*/ "RRggg#++e++D,ggggggg,,,,,,,=,,,,,,,,,,,,,,,,,,,,,,,gggggRR",
    /*26*/ "RRggg######ggggggggg,,,,,,,,=,,,,,,,,,,,,,,,,,,,,,,gggggRR",
    /*27*/ "RRgggggggggggggggggg,,,T,,,=,,,,T,,,,,T,,,,,T,,,,,gggggRR",
    /*28*/ "RRggggggg,,,,,,,,,,,,,,,,,,=,,,,,,,,,,,,,,,,,,,,,,gggggggRR",
    /*29*/ "RRggggggg,,,,,,,,,,,,,,,,,,=,,,,,,,,,,,,,,,,,,,,,,gggggggRR",
    /*30*/ "RRggggggg,,,,T,,,,,,,,,,,,,=,,T,,,,,,,,,T,,,,,,,,,gggggRRR",
    /*31*/ "RRggggggg,,,,,,,,,,,,,,,,,,=,,,,,,,,,,,,,,,,,,,,,,gggggRRRR",
    /*32*/ "RRgggggggggggggggggggg~~~~~=~~~~~gggggggggggggggggggRRRRRRR",
    /*33*/ "RRRRRRggggggggggg~~~~~~~~~=~~~~~~~~~ggggggggggggggRRRRRRRRR",
    /*34*/ "RRRRRRRRRRggggg~~~~~~~~~~~=~~~~~~~~~~~gggggggRRRRRRRRRRRRRR",
    /*35*/ "############################################################",
};

// Zone 2: ALPINE APPROACH + CHRYSALIS-DEEP
static const std::vector<std::string> MAP2 = {
    /*00*/ "^^^^^^^^^^^^^^^^^^^^^^^^^^^^X^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^",
    /*01*/ "^^^^^^^^^^^ssssssssssssssss=sssssssssssssssssssssssssss^^^^^",
    /*02*/ "^^^^^^^sssssssssssssssssss=ssssssssssssssssssssssssssss^^^^^",
    /*03*/ "^^^^^ssssss##########sssss=sssssssssssssssssssss^^^^^^^sssss",
    /*04*/ "^^^^ssssss,#ssssssss#sssss=sssssssssssssssssssss^^^^^^^sssss",
    /*05*/ "^^^sssssss,#sooossss#sssss=ssssssss################sssssssss",
    /*06*/ "^^^sssssss,D sssssss#sssss=ssssssss#  CHRYSALIS   #sssssssss",
    /*07*/ "^^^sssssss,#sssssss+#sssss=ssssssss#   OUTPOST    #sssssssss",
    /*08*/ "^^^^ssssss,##########sssss=ssssssss#  ++++++++++  #sssssssss",
    /*09*/ "^^^^^ssssss,,,,,,,,,,sssss=ssssssss#  +k+++++++   #sssssssss",
    /*10*/ "^^^^^^sssss,,,,,,,,,,ss====ssssssss#  ++++++++++  #sssssssss",
    /*11*/ "^^^^^^^ssss,,,,,,,,,,ss====sssssss,D  +b++++++b+  #sssssssss",
    /*12*/ "^^^^^^^^sss,,,,,,,,,,sssss=sssssss,################sssssssss",
    /*13*/ "^^^^^^^^^ss,,,,,,,,,,sssss=ssssssssssssssssssssssssssssssss^",
    /*14*/ "^^^^^^^^^^^^,,,,,,,,,,ssss=sssssssssssssssssssssssssssssss^^",
    /*15*/ "^^^^^vvvvvvv,,,,,,,,,,ssss=sssssssssssssssssssssssssssssss^^",
    /*16*/ "^^^^vvvvvvvv,,,,,,,,,,ssss=sssssssssssssssssssssssssssssss^^",
    /*17*/ "^^^vvvv#################ss=ss############################^^^",
    /*18*/ "^^vvvv##                  =                            ##^^^",
    /*19*/ "^^vvv##  CHRYSALIS-DEEP   =    LOWER COMPLEX          ###^^^",
    /*20*/ "^^vvv#  ##############    =    ####################    ##^^^",
    /*21*/ "^^vvv#  #+++++++++++##    =    #+++++++++++++++++++#    #^^^",
    /*22*/ "^^vvv#  #+++++k+++++ D    =    D++++c++++++++++++++#    #^^^",
    /*23*/ "^^vvv#  #++++++++++b+#    =    #++++++++b+++b++++++#    #^^^",
    /*24*/ "^^vvv#  ##############    =    ####################    ##^^^",
    /*25*/ "^^^^^#                                                 #^^^^",
    /*26*/ "^^^^^#    ######################################       #^^^^",
    /*27*/ "^^^^^#    #  ANIMUS SERVER VAULT                #      #^^^^",
    /*28*/ "^^^^^#    # ++++++++++++++++++++++++++++++++++  #      #^^^^",
    /*29*/ "^^^^^#    # ++++c+++++++++++++++++++++++++c+++  #      #^^^^",
    /*30*/ "^^^^^#    # +++++++++++++++++++++++++++++++++++  #      #^^^^",
    /*31*/ "^^^^^#    ########################################      #^^^^",
    /*32*/ "^^^^^#                                                 #^^^^",
    /*33*/ "^^^^^##################################################^^^^^",
    /*34*/ "^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^",
    /*35*/ "^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^",
};

// ─── NPC ──────────────────────────────────────────────────────
enum NpcFaction
{
    FAC_BUREAU9,
    FAC_CADUCEUS,
    FAC_CIVILIAN,
    FAC_COVENANT
};
enum NpcState
{
    STATE_PATROL,
    STATE_SUSPICIOUS,
    STATE_ALERT,
    STATE_IDLE,
    STATE_RETURN
};

struct NPC
{
    float x, y;
    float vx = 0, vy = 0;
    int zone;
    NpcFaction faction;
    NpcState state = STATE_PATROL;
    bool alive = true;

    // Patrol
    std::vector<std::pair<float, float>> waypoints;
    int wpIdx = 0;
    float wpTimer = 0;
    float patrolSpeed = 1.4f;

    // Detection
    float detectRange = 6.0f;
    float detectAngle = 70.0f; // degrees each side
    float detectProgress = 0;  // 0..1 → alert
    float alertTimer = 0;

    // Direction the NPC faces (radians)
    float facingAngle = 0;

    // Return-to-patrol
    float returnX = 0, returnY = 0;

    // Identity
    std::string name;
    std::string dialogue;
    Col color{200, 200, 200};
    Col coneColor{255, 200, 0, 60};
};

// ─── Document (intel pickup) ──────────────────────────────────
struct Document
{
    int id;
    int zone;
    float x, y;
    bool collected = false;
    std::string title;
    std::string body; // multi-line, '\n' separated
    Col color = P::DOCGOLD;
};

// ─── Zone transition ──────────────────────────────────────────
struct Transition
{
    int fromZone, toZone;
    int tx, ty;           // tile position
    float spawnX, spawnY; // where player spawns in new zone (tile coords)
};

// ─── Player ───────────────────────────────────────────────────
struct Player
{
    float x = 5, y = 8;
    float vx = 0, vy = 0;
    bool crouching = false;
    bool sprinting = false;
    float noiseLevel = 0; // 0..1
    int lives = 3;
    int zone = 0;
    std::vector<int> inventory;
    int captureFlash = 0; // countdown for red flash
    bool isDead = false;
};

// ─── Game state ───────────────────────────────────────────────
enum GameState
{
    GS_TITLE,
    GS_PLAYING,
    GS_DIALOGUE,
    GS_JOURNAL,
    GS_GAMEOVER,
    GS_WIN,
    GS_PAUSE
};

// ─── Text rendering helper ───────────────────────────────────
class TextRenderer
{
public:
    TTF_Font *fontLg = nullptr;
    TTF_Font *fontMd = nullptr;
    TTF_Font *fontSm = nullptr;
    SDL_Renderer *ren = nullptr;

    bool init(SDL_Renderer *r)
    {
        ren = r;
        fontLg = TTF_OpenFont(FONT_PATH, 22);
        fontMd = TTF_OpenFont(FONT_PATH, 15);
        fontSm = TTF_OpenFont(FONT_PATH, 11);
        return fontLg && fontMd && fontSm;
    }
    ~TextRenderer()
    {
        if (fontLg)
            TTF_CloseFont(fontLg);
        if (fontMd)
            TTF_CloseFont(fontMd);
        if (fontSm)
            TTF_CloseFont(fontSm);
    }

    void draw(const std::string &text, int x, int y, Col c, TTF_Font *f)
    {
        if (!f || text.empty())
            return;
        SDL_Color sc{c.r, c.g, c.b, c.a};
        SDL_Surface *surf = TTF_RenderText_Blended(f, text.c_str(), sc);
        if (!surf)
            return;
        SDL_Texture *tex = SDL_CreateTextureFromSurface(ren, surf);
        SDL_Rect dst{x, y, surf->w, surf->h};
        SDL_FreeSurface(surf);
        if (tex)
        {
            SDL_RenderCopy(ren, tex, nullptr, &dst);
            SDL_DestroyTexture(tex);
        }
    }
    void drawLg(const std::string &t, int x, int y, Col c = P::WHITE) { draw(t, x, y, c, fontLg); }
    void drawMd(const std::string &t, int x, int y, Col c = P::WHITE) { draw(t, x, y, c, fontMd); }
    void drawSm(const std::string &t, int x, int y, Col c = P::LIGHTGRAY) { draw(t, x, y, c, fontSm); }

    // Centred horizontally
    void drawCentred(const std::string &t, int y, Col c, TTF_Font *f, int areaW = SCR_W)
    {
        if (!f)
            return;
        int w, h;
        TTF_SizeText(f, t.c_str(), &w, &h);
        draw(t, (areaW - w) / 2, y, c, f);
    }
    void drawCentredLg(const std::string &t, int y, Col c = P::WHITE) { drawCentred(t, y, c, fontLg); }
    void drawCentredMd(const std::string &t, int y, Col c = P::WHITE) { drawCentred(t, y, c, fontMd); }

    // Wrapped text (returns number of lines drawn)
    int drawWrapped(const std::string &text, int x, int y, int maxW, Col c, TTF_Font *f, int lineH = 18)
    {
        if (!f)
            return 0;
        std::istringstream ss(text);
        std::string line;
        int row = 0;
        std::string para;
        auto tryLine = [&]()
        {
            int w, h;
            TTF_SizeText(f, para.c_str(), &w, &h);
            if (w > maxW && para.find(' ') != std::string::npos)
            {
                // split at last space
                auto pos = para.rfind(' ');
                std::string part = para.substr(0, pos);
                draw(part, x, y + row * lineH, c, f);
                row++;
                para = para.substr(pos + 1);
            }
        };
        while (std::getline(ss, line, '\n'))
        {
            para = line;
            while (true)
            {
                int w, h;
                if (para.empty())
                {
                    break;
                }
                TTF_SizeText(f, para.c_str(), &w, &h);
                if (w <= maxW)
                {
                    draw(para, x, y + row * lineH, c, f);
                    row++;
                    para = "";
                    break;
                }
                else
                    tryLine();
            }
        }
        return row;
    }
};

// ─── Main Game class ─────────────────────────────────────────
class Game
{
public:
    SDL_Window *win = nullptr;
    SDL_Renderer *ren = nullptr;
    TextRenderer txt;
    bool running = true;

    GameState state = GS_TITLE;
    Player player;
    std::vector<NPC> npcs;
    std::vector<Document> docs;
    std::vector<Transition> transitions;

    // Maps
    const std::vector<std::string> *maps[3] = {&MAP0, &MAP1, &MAP2};
    static const int TOTAL_DOCS = 8;

    // Camera (in pixels)
    float camX = 0, camY = 0;

    // Dialogue state
    std::string dlgTitle, dlgBody;
    int dlgDocId = -1;

    // Journal state
    int journalPage = 0;

    // Tick
    Uint32 lastTick = 0;

    // Zone names
    static constexpr const char *ZONE_NAMES[3] = {
        "LAUSANNE DISTRICT", "VARENHOLM", "ALPINE FACILITY"};

    bool init()
    {
        if (SDL_Init(SDL_INIT_VIDEO) < 0)
        {
            std::cerr << "SDL init: " << SDL_GetError() << "\n";
            return false;
        }
        if (TTF_Init() < 0)
        {
            std::cerr << "TTF init: " << TTF_GetError() << "\n";
            return false;
        }
        win = SDL_CreateWindow("CHRYSALIS: THE THINNING WORLD",
                               SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, SCR_W, SCR_H, 0);
        if (!win)
            return false;
        ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
        if (!ren)
            return false;
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
        txt.init(ren);
        setupWorld();
        lastTick = SDL_GetTicks();
        return true;
    }

    char mapAt(int zone, int tx, int ty)
    {
        auto *m = maps[zone];
        if (ty < 0 || ty >= (int)m->size())
            return '#';
        auto &row = (*m)[ty];
        if (tx < 0 || tx >= (int)row.size())
            return '#';
        return row[tx];
    }

    void setupWorld()
    {
        setupTransitions();
        setupDocs();
        setupNPCs();
        player.x = 5;
        player.y = 8;
        player.zone = 0;
    }

    void setupTransitions()
    {
        transitions = {
            {0, 1, 28, 0, 28.0f, 33.0f}, // Zone0→1: walk north at exit tile
            {1, 2, 28, 0, 28.0f, 33.0f}, // Zone1→2
            {2, 0, 0, -1, 0, 0},         // (no return needed for story)
        };
    }

    void setupDocs()
    {
        docs = {
            // Zone 0
            {0, 0, 8, 8, false,
             "MISSION BRIEFING — OPERATION CHRYSALIS",
             "From: Commander S. Adeyemi, Bureau 9\n"
             "Classification: EYES ONLY\n\n"
             "OPERATIVE,\n\n"
             "Our target is the ANIMUS Network. Chrysalis is dissolved\n"
             "but the server infrastructure remains unlocated. Three\n"
             "factions are racing us to it.\n\n"
             "Priority: collect all available intelligence.\n"
             "Avoid Caduceus Security operatives — they are armed\n"
             "and will use lethal force without warning.\n\n"
             "The passengers inside ANIMUS may be legally alive.\n"
             "We cannot allow Lethe Covenant to reach them first.\n\n"
             "— Adeyemi"},
            {1, 0, 40, 10, false,
             "VENN INTERNAL MEMO — LETHE ACQUISITION",
             "To: Metamorphosis Labs, Singapore\n"
             "Re: Chrysalis IP Acquisition — Phase 2\n\n"
             "Legal has cleared the acquisition of 214 Chrysalis\n"
             "patent assets. Priority target remains the Lethe-7\n"
             "synthesis pathway.\n\n"
             "Estimated commercial value of therapeutic memory\n"
             "editing market (2030-2040): €1.2 trillion.\n\n"
             "Note: Bureau 9 is watching us. Keep all Lethe-series\n"
             "lab work categorised under 'Neuroplasticity Research'.\n"
             "Metamorphosis Labs must not appear in any filing.\n\n"
             "VENN Legal & Compliance Division"},
            // Zone 1
            {2, 1, 10, 9, false,
             "MERIDIAN FOUNDATION — CLINIC LOG 14-B",
             "VARENHOLM FIELD STATION\n"
             "Dr. I. Ferris — Principal Investigator\n\n"
             "Day 7: Lethe-4 aerosolization proceeding as modelled.\n"
             "Municipal water supply delivery confirmed. No civilian\n"
             "awareness of compound presence.\n\n"
             "Day 9: First symptomatic presentations observed.\n"
             "Subjects showing anterograde amnesia onset.\n"
             "312 subjects in the effective zone.\n\n"
             "Day 11: Withdrawal of compound. Suppression team\n"
             "dispatched. Cover narrative: industrial contamination.\n\n"
             "Note: This log is classified IMAGO-RED.\n"
             "Destruction protocol on completion."},
            {3, 1, 34, 19, false,
             "VARENHOLM — 2001 INCIDENT REPORT",
             "Norwegian Ministry of Health — Internal Review\n"
             "(This document was suppressed.)\n\n"
             "218 residents affected. Cognitive deficit profiles\n"
             "are inconsistent with any known industrial solvent.\n"
             "Pattern matches experimental Class-A amnestic agents.\n\n"
             "Dr. Lindqvist (lead assessor) formally requests\n"
             "criminal investigation referral.\n\n"
             "MARGIN NOTE (handwritten):\n"
             "'Lindqvist — Do not escalate. See attached letter\n"
             " from Meridian Foundation re: ongoing programme.'\n\n"
             "Lindqvist's referral was never filed.\n"
             "He resigned in March 2002."},
            {4, 1, 10, 25, false,
             "PERSONAL JOURNAL — RESIDENT, VARENHOLM",
             "I found this in a house on the north street.\n"
             "The handwriting changes halfway through.\n\n"
             "--- [First half, firm hand] ---\n"
             "Tuesday. Market day. Picked up bread.\n"
             "Lars came for dinner. Good weather.\n\n"
             "--- [Second half, shaky, confused] ---\n"
             "Where is this. I do not know this room.\n"
             "I live here. I have always lived here.\n"
             "Why is it different every time I look.\n"
             "Tuesday. Market. Bread. Lars.\n"
             "I must write this down before I forget.\n"
             "Tuesday. Market. Bread. Lars.\n"
             "Tuesday.\n"
             "Tuesday."},
            // Zone 2
            {5, 2, 10, 8, false,
             "CADUCEUS SECURITY — ALPINE ROTATION ORDERS",
             "CHRYSALIS-DEEP — SECURITY DIRECTIVE\n"
             "Clearance: IMAGO-GOLD\n\n"
             "Perimeter teams: 6-hour rotations.\n"
             "Inner vault: 12-hour rotations.\n\n"
             "STANDING ORDERS:\n"
             "- All unauthorised personnel are to be detained.\n"
             "- If detention is not possible: neutralise.\n"
             "- Bureau 9 credentials are NOT valid inside this\n"
             "  facility under any circumstances.\n\n"
             "REMINDER: You are protecting the most significant\n"
             "scientific achievement in human history.\n"
             "Vayne trusted us with this.\n\n"
             "— Caduceus Command, Lethe Covenant Directorate"},
            {6, 2, 47, 22, false,
             "ANIMUS NETWORK — POWER ANALYSIS (BUREAU 9)",
             "Technical Estimate — Eyes Only\n"
             "Analyst: Dr. P. Osei, Bureau 9 Technical Division\n\n"
             "Power draw consistent with: 12-18 megawatt facility.\n"
             "Likely location: Alpine region, hydroelectric supply.\n"
             "Swiss-Austrian-Italian tri-border zone.\n\n"
             "ANIMUS is not a passive storage system.\n"
             "It is actively running processes.\n\n"
             "If Vayne's pattern is running, it has had 15 years\n"
             "of continuous operation, access to 3,846 other\n"
             "neural patterns, and no interaction with the\n"
             "outside world.\n\n"
             "What it has become in that time is unknown.\n"
             "I am not certain we should find out."},
            {7, 2, 36, 29, false,
             "ANIMUS PRIMARY NODE — COORDINATES [CLASSIFIED]",
             "DREVKOV NETWORK — FINAL INTELLIGENCE PACKET\n\n"
             "We've been sitting on this for two years.\n"
             "Waiting for the right hand to pass it to.\n\n"
             "ANIMUS PRIMARY NODE:\n"
             "  Location: Sub-alpine facility, 1,840m ASL\n"
             "  Grid ref: [REDACTED — see attached key]\n"
             "  Entry: Tunnel C, hydroelectric access shaft\n"
             "  Power source: Diverted from Mauvoisin dam\n\n"
             "The console was accessed 11 days ago.\n"
             "Session duration: 9 hours, 14 minutes.\n"
             "Origin: untraceable.\n\n"
             "Operative: someone is already talking to it.\n"
             "We don't know who. We don't know what it said back.\n\n"
             "— A. Drevkov"},
        };
    }

    void addNPC(float x, float y, int z, NpcFaction f, const std::string &name,
                const std::string &dlg, Col color, float speed = 1.4f,
                std::vector<std::pair<float, float>> patrol = {}, float range = 6.f)
    {
        NPC n;
        n.x = x;
        n.y = y;
        n.zone = z;
        n.faction = f;
        n.name = name;
        n.dialogue = dlg;
        n.color = color;
        n.patrolSpeed = speed;
        n.waypoints = patrol;
        n.returnX = x;
        n.returnY = y;
        n.detectRange = range;
        if (f == FAC_CADUCEUS || f == FAC_COVENANT)
        {
            n.coneColor = {255, 60, 60, 55};
            n.state = STATE_PATROL;
        }
        else
        {
            n.state = STATE_IDLE;
            n.detectRange = 3.f;
        }
        npcs.push_back(n);
    }

    void setupNPCs()
    {
        npcs.clear();

        // ── Zone 0 ──
        // Commander Adeyemi (friendly, briefing giver)
        addNPC(7, 9, 0, FAC_BUREAU9, "Cmdr. Adeyemi",
               "Operative. Pick up that briefing document.\n"
               "The VENN Tower has documents we need.\n"
               "Three Caduceus guards patrol the south side.\n"
               "Don't get spotted.",
               {0, 160, 220}, 0.0f, {});

        // Bureau 9 agent (idle)
        addNPC(5, 10, 0, FAC_BUREAU9, "Agent Marsh",
               "Watch yourself out there.\n"
               "Caduceus doesn't take prisoners.\n"
               "Varenholm is the next lead. Head north.",
               {80, 140, 200}, 0.0f, {});

        // Caduceus guards – Zone 0 (patrolling outside VENN)
        addNPC(35, 13, 0, FAC_CADUCEUS, "Caduceus Guard",
               "", {180, 50, 50}, 1.5f,
               {{32, 13}, {40, 13}, {40, 16}, {32, 16}}, 7.f);
        addNPC(40, 6, 0, FAC_CADUCEUS, "Caduceus Guard",
               "", {180, 50, 50}, 1.4f,
               {{28, 5}, {45, 5}, {45, 12}, {28, 12}}, 7.f);
        addNPC(30, 20, 0, FAC_CADUCEUS, "Caduceus Patrol",
               "", {180, 50, 50}, 1.6f,
               {{28, 18}, {44, 18}, {44, 28}, {28, 28}}, 6.f);

        // ── Zone 1 ──
        // Survivor (confused NPC)
        addNPC(5, 24, 1, FAC_CIVILIAN, "A Survivor",
               "Tuesday. Market day. Lars came to dinner.\n"
               "Tuesday. Is it Tuesday?\n"
               "I can't remember why I came outside.\n"
               "Tuesday. Market. Bread.",
               {200, 200, 180}, 0.0f, {});

        // Caduceus cleanup crew
        addNPC(25, 11, 1, FAC_CADUCEUS, "Caduceus Cleanup",
               "", {180, 50, 50}, 1.4f,
               {{10, 10}, {40, 10}, {40, 20}, {10, 20}}, 7.f);
        addNPC(40, 20, 1, FAC_CADUCEUS, "Caduceus Cleanup",
               "", {180, 50, 50}, 1.5f,
               {{30, 16}, {50, 16}, {50, 25}, {30, 25}}, 6.5f);
        addNPC(15, 18, 1, FAC_CADUCEUS, "Caduceus Cleanup",
               "", {180, 50, 50}, 1.3f,
               {{5, 17}, {25, 17}, {25, 28}, {5, 28}}, 7.f);
        addNPC(28, 30, 1, FAC_CADUCEUS, "Caduceus Patrol",
               "", {180, 50, 50}, 1.6f,
               {{10, 28}, {45, 28}, {45, 34}, {10, 34}}, 6.f);

        // ── Zone 2 ──
        // Caduceus heavy guards
        addNPC(8, 14, 2, FAC_CADUCEUS, "Caduceus HeavyArm",
               "", {200, 30, 30}, 1.3f,
               {{5, 13}, {15, 13}, {15, 18}, {5, 18}}, 8.f);
        addNPC(22, 16, 2, FAC_CADUCEUS, "Caduceus HeavyArm",
               "", {200, 30, 30}, 1.4f,
               {{15, 14}, {30, 14}, {30, 18}, {15, 18}}, 8.f);
        addNPC(40, 14, 2, FAC_CADUCEUS, "Caduceus HeavyArm",
               "", {200, 30, 30}, 1.3f,
               {{32, 12}, {52, 12}, {52, 17}, {32, 17}}, 8.f);
        addNPC(25, 22, 2, FAC_CADUCEUS, "Caduceus Guard",
               "", {200, 30, 30}, 1.5f,
               {{20, 20}, {35, 20}, {35, 25}, {20, 25}}, 7.f);
        addNPC(10, 22, 2, FAC_CADUCEUS, "Caduceus Guard",
               "", {200, 30, 30}, 1.4f,
               {{5, 20}, {18, 20}, {18, 25}, {5, 25}}, 7.f);

        // Lethe Covenant scientist
        addNPC(38, 29, 2, FAC_COVENANT, "Covenant Scientist",
               "", {140, 40, 200}, 1.2f,
               {{30, 28}, {50, 28}, {50, 32}, {30, 32}}, 7.f);

        // Drevkov (appears in Zone 2 vault area, friendly)
        addNPC(30, 29, 2, FAC_BUREAU9, "Anya Drevkov",
               "You found it. The vault.\n"
               "The coordinates are in that terminal.\n"
               "Get them out. Bureau 9 needs them NOW.\n"
               "Don't let Covenant reach the console.",
               {50, 200, 160}, 0.0f, {});
    }

    // ─── Main loop ───────────────────────────────────────────
    void run()
    {
        while (running)
        {
            Uint32 now = SDL_GetTicks();
            float dt = (now - lastTick) / 1000.0f;
            if (dt > 0.05f)
                dt = 0.05f;
            lastTick = now;

            handleEvents();
            if (state == GS_PLAYING)
            {
                updatePlayer(dt);
                updateNPCs(dt);
                checkPickups();
                checkTransitions();
                checkCapture();
            }
            render(dt);
            SDL_RenderPresent(ren);
        }
    }

    // ─── Input ───────────────────────────────────────────────
    const Uint8 *keys = nullptr;
    bool ePressed = false, tabPressed = false, escPressed = false;
    bool eWasDown = false, tabWasDown = false, escWasDown = false;

    void handleEvents()
    {
        keys = SDL_GetKeyboardState(nullptr);
        SDL_Event e;
        while (SDL_PollEvent(&e))
        {
            if (e.type == SDL_QUIT)
                running = false;
            if (e.type == SDL_KEYDOWN)
            {
                if (e.key.keysym.sym == SDLK_e && !eWasDown)
                    ePressed = true;
                if (e.key.keysym.sym == SDLK_TAB && !tabWasDown)
                    tabPressed = true;
                if (e.key.keysym.sym == SDLK_j && !tabWasDown)
                    tabPressed = true;
                if (e.key.keysym.sym == SDLK_ESCAPE && !escWasDown)
                    escPressed = true;
            }
        }
        eWasDown = keys[SDL_SCANCODE_E];
        tabWasDown = keys[SDL_SCANCODE_TAB] || keys[SDL_SCANCODE_J];
        escWasDown = keys[SDL_SCANCODE_ESCAPE];

        // State transitions from input
        if (state == GS_TITLE)
        {
            if (ePressed || keys[SDL_SCANCODE_RETURN] || keys[SDL_SCANCODE_SPACE])
                state = GS_PLAYING;
        }
        else if (state == GS_DIALOGUE)
        {
            if (ePressed || escPressed || keys[SDL_SCANCODE_RETURN])
                state = GS_PLAYING;
        }
        else if (state == GS_JOURNAL)
        {
            if (escPressed || tabPressed)
                state = GS_PLAYING;
            if (ePressed || keys[SDL_SCANCODE_RIGHT])
            {
                int collected = 0;
                for (auto &d : docs)
                    if (d.collected)
                        collected++;
                if (journalPage < collected - 1)
                    journalPage++;
            }
            if (keys[SDL_SCANCODE_LEFT] && journalPage > 0)
                journalPage--;
        }
        else if (state == GS_GAMEOVER || state == GS_WIN)
        {
            if (ePressed || keys[SDL_SCANCODE_RETURN])
                resetGame();
        }
        else if (state == GS_PAUSE)
        {
            if (escPressed)
                state = GS_PLAYING;
        }
        else if (state == GS_PLAYING)
        {
            if (tabPressed)
            {
                state = GS_JOURNAL;
                journalPage = 0;
            }
            if (escPressed)
                state = GS_PAUSE;
        }

        ePressed = tabPressed = escPressed = false;
    }

    // ─── Player update ───────────────────────────────────────
    void updatePlayer(float dt)
    {
        if (player.isDead)
            return;
        player.crouching = keys[SDL_SCANCODE_LCTRL] || keys[SDL_SCANCODE_RCTRL];
        player.sprinting = (keys[SDL_SCANCODE_LSHIFT] || keys[SDL_SCANCODE_RSHIFT]) && !player.crouching;

        float speed = player.crouching ? 1.5f : (player.sprinting ? 5.5f : 3.2f);
        float dx = 0, dy = 0;
        if (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP])
            dy -= 1;
        if (keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN])
            dy += 1;
        if (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT])
            dx -= 1;
        if (keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT])
            dx += 1;
        float mag = std::sqrt(dx * dx + dy * dy);
        if (mag > 0)
        {
            dx /= mag;
            dy /= mag;
        }

        float nx = player.x + dx * speed * dt;
        float ny = player.y + dy * speed * dt;

        // Collision (check corners of a 0.7 tile wide hitbox)
        float r = 0.35f;
        if (!tileBlocks(mapAt(player.zone, (int)(nx + r), (int)(player.y + r))) &&
            !tileBlocks(mapAt(player.zone, (int)(nx + r), (int)(player.y - r))) &&
            !tileBlocks(mapAt(player.zone, (int)(nx - r), (int)(player.y + r))) &&
            !tileBlocks(mapAt(player.zone, (int)(nx - r), (int)(player.y - r))))
            player.x = nx;
        if (!tileBlocks(mapAt(player.zone, (int)(player.x + r), (int)(ny + r))) &&
            !tileBlocks(mapAt(player.zone, (int)(player.x + r), (int)(ny - r))) &&
            !tileBlocks(mapAt(player.zone, (int)(player.x - r), (int)(ny + r))) &&
            !tileBlocks(mapAt(player.zone, (int)(player.x - r), (int)(ny - r))))
            player.y = ny;

        // Noise
        float targetNoise = player.sprinting ? 1.0f : (player.crouching ? 0.1f : 0.35f);
        if (mag == 0)
            targetNoise = 0;
        player.noiseLevel += (targetNoise - player.noiseLevel) * dt * 5.f;

        // Camera (smooth follow)
        float targetCX = player.x * TS - SCR_W / 2.f + TS / 2.f;
        float targetCY = player.y * TS - GAME_H / 2.f + TS / 2.f;
        float camMaxX = MAP_W * TS - SCR_W;
        float camMaxY = MAP_H * TS - GAME_H;
        targetCX = std::max(0.f, std::min(targetCX, (float)camMaxX));
        targetCY = std::max(0.f, std::min(targetCY, (float)camMaxY));
        camX += (targetCX - camX) * dt * 8.f;
        camY += (targetCY - camY) * dt * 8.f;

        // E to interact
        if (eWasDown)
        {
            // Check nearby NPCs (friendly)
            for (auto &n : npcs)
            {
                if (n.zone != player.zone || !n.alive)
                    continue;
                if (n.faction == FAC_CADUCEUS || n.faction == FAC_COVENANT)
                    continue;
                float dx2 = n.x - player.x, dy2 = n.y - player.y;
                if (std::sqrt(dx2 * dx2 + dy2 * dy2) < 1.8f && !n.dialogue.empty())
                {
                    dlgTitle = n.name;
                    dlgBody = n.dialogue;
                    dlgDocId = -1;
                    state = GS_DIALOGUE;
                    return;
                }
            }
        }

        if (player.captureFlash > 0)
            player.captureFlash--;
    }

    // ─── NPC update ──────────────────────────────────────────
    void updateNPCs(float dt)
    {
        for (auto &n : npcs)
        {
            if (n.zone != player.zone || !n.alive)
                continue;
            if (n.faction != FAC_CADUCEUS && n.faction != FAC_COVENANT)
                continue;

            // Facing angle follows movement
            if (std::abs(n.vx) + std::abs(n.vy) > 0.01f)
                n.facingAngle = std::atan2(n.vy, n.vx);

            // Line of sight check
            float ex = player.x - n.x, ey = player.y - n.y;
            float dist = std::sqrt(ex * ex + ey * ey);
            bool inRange = dist < n.detectRange;

            float playerAngle = std::atan2(ey, ex);
            float angleDiff = playerAngle - n.facingAngle;
            // normalise to -pi..pi
            while (angleDiff > M_PI)
                angleDiff -= 2 * M_PI;
            while (angleDiff < -M_PI)
                angleDiff += 2 * M_PI;

            bool inCone = std::abs(angleDiff) < (n.detectAngle * M_PI / 180.f);
            bool canSee = inRange && inCone;

            // Noise radius
            float noiseRadius = 2.0f + player.noiseLevel * 4.0f;
            bool hearsPlayer = dist < noiseRadius;

            if (player.crouching)
            {
                canSee = inRange && inCone && dist < n.detectRange * 0.5f;
            }

            // Detection accumulation
            if (canSee || hearsPlayer)
            {
                float rate = canSee ? 0.6f : 0.2f;
                n.detectProgress = std::min(1.f, n.detectProgress + rate * dt);
                if (n.detectProgress >= 1.f && n.state != STATE_ALERT)
                    n.state = STATE_ALERT;
                else if (n.detectProgress > 0.4f && n.state == STATE_PATROL)
                    n.state = STATE_SUSPICIOUS;
            }
            else
            {
                n.detectProgress = std::max(0.f, n.detectProgress - 0.25f * dt);
                if (n.detectProgress < 0.01f && n.state == STATE_SUSPICIOUS)
                    n.state = STATE_PATROL;
            }

            // Alert timer
            if (n.state == STATE_ALERT)
            {
                n.alertTimer += dt;
                if (n.alertTimer > 8.f && !canSee && dist > 3.f)
                {
                    n.state = STATE_RETURN;
                    n.alertTimer = 0;
                }
            }

            // Movement
            float nx = n.x, ny = n.y;
            float spd = n.patrolSpeed;
            if (n.state == STATE_ALERT)
                spd = 3.5f;
            else if (n.state == STATE_SUSPICIOUS)
                spd = 1.8f;

            float tx = n.x, ty = n.y;
            if (n.state == STATE_ALERT)
            {
                tx = player.x;
                ty = player.y;
            }
            else if (n.state == STATE_RETURN)
            {
                tx = n.returnX;
                ty = n.returnY;
                if (std::abs(n.x - n.returnX) < 0.3f && std::abs(n.y - n.returnY) < 0.3f)
                {
                    n.state = STATE_PATROL;
                    n.detectProgress = 0;
                }
            }
            else if (n.state == STATE_PATROL && !n.waypoints.empty())
            {
                auto &wp = n.waypoints[n.wpIdx];
                tx = wp.first;
                ty = wp.second;
                if (std::abs(n.x - tx) < 0.35f && std::abs(n.y - ty) < 0.35f)
                {
                    n.wpIdx = (n.wpIdx + 1) % (int)n.waypoints.size();
                }
            }

            float mdx = tx - n.x, mdy = ty - n.y;
            float m = std::sqrt(mdx * mdx + mdy * mdy);
            if (m > 0.1f)
            {
                mdx /= m;
                mdy /= m;
                n.vx = mdx;
                n.vy = mdy;
                nx = n.x + mdx * spd * dt;
                ny = n.y + mdy * spd * dt;
                // simple collision
                if (!tileBlocks(mapAt(n.zone, (int)(nx + 0.25f), (int)(n.y + 0.25f))) &&
                    !tileBlocks(mapAt(n.zone, (int)(nx - 0.25f), (int)(n.y + 0.25f))))
                    n.x = nx;
                if (!tileBlocks(mapAt(n.zone, (int)(n.x + 0.25f), (int)(ny + 0.25f))) &&
                    !tileBlocks(mapAt(n.zone, (int)(n.x - 0.25f), (int)(ny - 0.25f))))
                    n.y = ny;
                n.facingAngle = std::atan2(mdy, mdx);
            }
            else
            {
                n.vx = 0;
                n.vy = 0;
            }
        }
    }

    void checkPickups()
    {
        if (!eWasDown)
            return;
        for (auto &d : docs)
        {
            if (d.collected || d.zone != player.zone)
                continue;
            float dx = d.x - player.x, dy = d.y - player.y;
            if (std::sqrt(dx * dx + dy * dy) < 1.5f)
            {
                d.collected = true;
                player.inventory.push_back(d.id);
                dlgTitle = "DOCUMENT RECOVERED";
                dlgBody = "[" + d.title + "]\n\n" + d.body;
                dlgDocId = d.id;
                state = GS_DIALOGUE;
                // Check win condition
                int col = 0;
                for (auto &dd : docs)
                    if (dd.collected)
                        col++;
                if (col >= TOTAL_DOCS)
                {
                    state = GS_WIN;
                }
                return;
            }
        }
    }

    void checkTransitions()
    {
        int tx = (int)player.x, ty = (int)player.y;
        for (auto &t : transitions)
        {
            if (t.fromZone != player.zone)
                continue;
            if (tx == t.tx && ty == t.ty)
            {
                // Go to next zone
                int next = t.toZone;
                if (next >= 3)
                {
                    state = GS_WIN;
                    return;
                }
                player.zone = next;
                player.x = t.spawnX;
                player.y = t.spawnY;
                camX = player.x * TS - SCR_W / 2.f;
                camY = player.y * TS - GAME_H / 2.f;
                // reset all NPC detection in new zone
                for (auto &n : npcs)
                    if (n.zone == next)
                    {
                        n.state = STATE_PATROL;
                        n.detectProgress = 0;
                    }
                return;
            }
        }
        // Also check tile at player position
        char tile = mapAt(player.zone, tx, ty);
        if (tile == T_EXIT)
        {
            int next = player.zone + 1;
            if (next >= 3)
            {
                state = GS_WIN;
                return;
            }
            player.zone = next;
            player.x = 28;
            player.y = 33;
            camX = player.x * TS - SCR_W / 2.f;
            camY = player.y * TS - GAME_H / 2.f;
        }
    }

    void checkCapture()
    {
        for (auto &n : npcs)
        {
            if (n.zone != player.zone || !n.alive)
                continue;
            if (n.faction != FAC_CADUCEUS && n.faction != FAC_COVENANT)
                continue;
            if (n.state != STATE_ALERT)
                continue;
            float dx = n.x - player.x, dy = n.y - player.y;
            if (std::sqrt(dx * dx + dy * dy) < 0.9f)
            {
                // Captured!
                player.lives--;
                player.captureFlash = 60;
                // Reset player to zone start
                player.x = 5;
                player.y = 8;
                for (auto &nn : npcs)
                    if (nn.zone == player.zone)
                    {
                        nn.state = STATE_PATROL;
                        nn.detectProgress = 0;
                        nn.alertTimer = 0;
                    }
                if (player.lives <= 0)
                {
                    state = GS_GAMEOVER;
                }
                return;
            }
        }
    }

    void resetGame()
    {
        player = Player();
        setupWorld();
        camX = 0;
        camY = 0;
        state = GS_PLAYING;
    }

    // ─── RENDERING ───────────────────────────────────────────

    int worldToScreenX(float wx) { return (int)(wx * TS - camX); }
    int worldToScreenY(float wy) { return (int)(wy * TS - camY); }

    void renderTiles()
    {
        int startTX = (int)(camX / TS) - 1, endTX = startTX + SCR_W / TS + 2;
        int startTY = (int)(camY / TS) - 1, endTY = startTY + GAME_H / TS + 2;
        startTX = std::max(0, startTX);
        startTY = std::max(0, startTY);
        endTX = std::min(MAP_W - 1, endTX);
        endTY = std::min(MAP_H - 1, endTY);

        for (int ty = startTY; ty <= endTY; ty++)
        {
            for (int tx = startTX; tx <= endTX; tx++)
            {
                char t = mapAt(player.zone, tx, ty);
                int sx = tx * TS - (int)camX;
                int sy = ty * TS - (int)camY;
                Col c = tileColor(t, true);
                fillRect(ren, sx, sy, TS, TS, c);

                // Tile details
                if (t == T_ROAD || t == T_ROAD2)
                {
                    // Road markings
                    fillRect(ren, sx + TS / 2 - 1, sy, 2, TS, {55, 52, 60});
                }
                if (t == T_TREE)
                {
                    fillRect(ren, sx + 8, sy + 8, TS - 16, TS - 16, P::DARKGREEN);
                    fillRect(ren, sx + 10, sy + 10, TS - 20, TS - 20, P::GREEN);
                }
                if (t == T_WATER)
                {
                    fillRect(ren, sx + 2, sy + TS / 2 - 1, TS - 4, 2, P::WATERDK);
                    fillRect(ren, sx + 2, sy + TS * 3 / 4 - 1, TS - 4, 2, P::WATERDK);
                }
                if (t == T_TERM || t == T_SHELF || t == T_DESK)
                {
                    // Slight highlight
                    Col h = {(Uint8)std::min(255, (int)c.r + 30),
                             (Uint8)std::min(255, (int)c.g + 30),
                             (Uint8)std::min(255, (int)c.b + 30)};
                    fillRect(ren, sx + 3, sy + 3, TS - 6, TS - 6, h);
                    if (t == T_TERM)
                        fillRect(ren, sx + 5, sy + 5, TS - 10, TS - 10, P::TEAL);
                }
                if (t == T_EXIT)
                {
                    // Glowing exit
                    fillRect(ren, sx + 3, sy + 3, TS - 6, TS - 6, {50, 100, 20});
                    fillRect(ren, sx + 7, sy + 7, TS - 14, TS - 14, P::EXITGLOW);
                }
                if (t == T_ROCK || t == T_RUBBLE)
                {
                    fillRect(ren, sx + 3, sy + 3, 6, 6, {80, 75, 85});
                    fillRect(ren, sx + TS - 10, sy + TS - 10, 6, 6, {75, 70, 80});
                }
                // Wall top edge
                if (t == T_WALL || t == T_FENCE)
                {
                    fillRect(ren, sx, sy, TS, 3, {85, 82, 95});
                }
                // Snow sparkle
                if (t == T_SNOW || t == T_SNOW2)
                {
                    fillRect(ren, sx + 4, sy + 4, 3, 3, P::WHITE);
                    fillRect(ren, sx + TS - 8, sy + TS / 2, 2, 2, P::WHITE);
                }
            }
        }
    }

    void renderDetectionCones()
    {
        // Draw NPC detection cones as semi-transparent triangles (approx)
        for (auto &n : npcs)
        {
            if (n.zone != player.zone || !n.alive)
                continue;
            if (n.faction != FAC_CADUCEUS && n.faction != FAC_COVENANT)
                continue;

            int sx = worldToScreenX(n.x) + TS / 2;
            int sy = worldToScreenY(n.y) + TS / 2;

            // Draw cone as a fan of lines
            float coneHalf = n.detectAngle * M_PI / 180.f;
            int steps = 12;
            float range = n.detectRange * TS;

            SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
            Col cc = n.coneColor;
            if (n.state == STATE_ALERT)
                cc = {255, 30, 30, 80};
            else if (n.state == STATE_SUSPICIOUS)
                cc = {255, 200, 30, 70};
            SDL_SetRenderDrawColor(ren, cc.r, cc.g, cc.b, cc.a);

            for (int i = 0; i <= steps; i++)
            {
                float a = n.facingAngle - coneHalf + (2 * coneHalf * i) / steps;
                SDL_RenderDrawLine(ren, sx, sy,
                                   sx + (int)(cos(a) * range), sy + (int)(sin(a) * range));
            }
        }
    }

    void renderNPCs()
    {
        for (auto &n : npcs)
        {
            if (n.zone != player.zone || !n.alive)
                continue;
            int sx = worldToScreenX(n.x);
            int sy = worldToScreenY(n.y);
            int pad = 4;

            // Body
            fillRect(ren, sx + pad, sy + pad, TS - pad * 2, TS - pad * 2, n.color);

            // Faction indicator
            Col ind = P::GRAY;
            if (n.faction == FAC_CADUCEUS || n.faction == FAC_COVENANT)
                ind = P::DANGER;
            else if (n.faction == FAC_BUREAU9)
                ind = P::BLUE;
            else
                ind = P::CREAM;
            fillRect(ren, sx + TS / 2 - 2, sy + 1, 5, 5, ind);

            // Detection bar
            if ((n.faction == FAC_CADUCEUS || n.faction == FAC_COVENANT) && n.detectProgress > 0)
            {
                int barW = (int)((TS - 4) * n.detectProgress);
                Col bc = n.state == STATE_ALERT ? P::DANGER : P::CAUTION;
                fillRect(ren, sx + 2, sy - 5, TS - 4, 3, P::DARKGRAY);
                fillRect(ren, sx + 2, sy - 5, barW, 3, bc);
            }
        }
    }

    void renderDocuments()
    {
        for (auto &d : docs)
        {
            if (d.collected || d.zone != player.zone)
                continue;
            int sx = worldToScreenX(d.x);
            int sy = worldToScreenY(d.y);
            // Pulsing document icon
            Uint32 t = SDL_GetTicks();
            float pulse = 0.8f + 0.2f * std::sin(t / 300.f);
            Col dc = {(Uint8)(d.color.r * pulse), (Uint8)(d.color.g * pulse), (Uint8)(d.color.b * pulse)};
            fillRect(ren, sx + 6, sy + 4, TS - 12, TS - 8, dc);
            fillRect(ren, sx + 8, sy + 6, TS - 16, 2, P::BLACK);
            fillRect(ren, sx + 8, sy + 9, TS - 16, 2, P::BLACK);
            fillRect(ren, sx + 8, sy + 12, TS - 20, 2, P::BLACK);
        }
    }

    void renderPlayer()
    {
        int sx = worldToScreenX(player.x);
        int sy = worldToScreenY(player.y);

        // Shadow
        fillRect(ren, sx + 6, sy + TS - 4, TS - 12, 4, {0, 0, 0, 60});

        int pad = player.crouching ? 8 : 3;
        // Body
        Col body = {50, 180, 220};
        if (player.sprinting)
            body = {100, 220, 255};
        fillRect(ren, sx + pad, sy + pad, TS - pad * 2, TS - pad * 2, body);
        // Head
        fillRect(ren, sx + TS / 2 - 4, sy + pad, 8, 8, P::CREAM);

        // Noise ring
        if (player.noiseLevel > 0.2f)
        {
            float r = player.noiseLevel * 3.5f * TS;
            SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
            SDL_SetRenderDrawColor(ren, 255, 200, 50, (Uint8)(player.noiseLevel * 30));
            for (int i = 0; i < 8; i++)
            {
                float a = i * M_PI / 4;
                float a2 = (i + 0.5f) * M_PI / 4;
                SDL_RenderDrawLine(ren,
                                   sx + TS / 2 + (int)(cos(a) * r), sy + TS / 2 + (int)(sin(a) * r),
                                   sx + TS / 2 + (int)(cos(a2) * r * .9f), sy + TS / 2 + (int)(sin(a2) * r * .9f));
            }
        }

        // Capture flash
        if (player.captureFlash > 0)
        {
            SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
            Uint8 alpha = (Uint8)(std::min(255, player.captureFlash * 8));
            SDL_SetRenderDrawColor(ren, 220, 30, 30, alpha);
            SDL_Rect overlay{0, 0, SCR_W, GAME_H};
            SDL_RenderFillRect(ren, &overlay);
        }
    }

    void renderHUD()
    {
        // HUD background
        fillRect(ren, 0, GAME_H, SCR_W, HUD_H, {12, 12, 16});
        fillRect(ren, 0, GAME_H, SCR_W, 1, {50, 48, 58});

        // Zone name
        txt.drawMd(ZONE_NAMES[player.zone], 12, GAME_H + 8, P::LIGHTGRAY);

        // Lives
        txt.drawSm("LIVES", 12, GAME_H + 30, P::GRAY);
        for (int i = 0; i < 3; i++)
        {
            Col lc = (i < player.lives) ? P::BLUE : P::DARKGRAY;
            fillRect(ren, 12 + i * 18, GAME_H + 44, 14, 14, lc);
        }

        // Docs collected
        int collected = 0;
        for (auto &d : docs)
            if (d.collected)
                collected++;
        txt.drawSm("INTEL", 80, GAME_H + 30, P::GRAY);
        txt.drawMd(std::to_string(collected) + "/8", 80, GAME_H + 44, P::DOCGOLD);

        // Stealth indicator
        txt.drawSm("STATUS", 160, GAME_H + 30, P::GRAY);
        std::string statusStr = "NORMAL";
        Col statusCol = P::SAFE;
        // Check if any guard is suspicious/alert nearby
        for (auto &n : npcs)
        {
            if (n.zone != player.zone)
                continue;
            if (n.state == STATE_ALERT)
            {
                statusStr = "ALERT!";
                statusCol = P::DANGER;
                break;
            }
            if (n.state == STATE_SUSPICIOUS)
            {
                statusStr = "CAUTION";
                statusCol = P::CAUTION;
            }
        }
        if (player.crouching)
        {
            statusStr = "CROUCH";
            statusCol = P::TEAL;
        }
        if (player.sprinting)
        {
            statusStr = "SPRINT!";
            statusCol = P::AMBER;
        }
        txt.drawMd(statusStr, 160, GAME_H + 44, statusCol);

        // Noise meter
        txt.drawSm("NOISE", 270, GAME_H + 30, P::GRAY);
        fillRect(ren, 270, GAME_H + 46, 80, 8, {30, 30, 35});
        fillRect(ren, 270, GAME_H + 46, (int)(player.noiseLevel * 80), 8,
                 player.noiseLevel > 0.7f ? P::DANGER : P::AMBER);

        // Controls hint
        txt.drawSm("WASD:move  SHIFT:sprint  CTRL:crouch  E:interact  TAB:journal",
                   370, GAME_H + 35, P::GRAY);

        // Zone progress bar (docs in this zone)
        int zDocs = 0, zCol = 0;
        for (auto &d : docs)
        {
            if (d.zone == player.zone)
            {
                zDocs++;
                if (d.collected)
                    zCol++;
            }
        }
        txt.drawSm("ZONE DOCS", 370, GAME_H + 55, P::GRAY);
        if (zDocs > 0)
        {
            fillRect(ren, 460, GAME_H + 57, 80, 6, {30, 30, 35});
            fillRect(ren, 460, GAME_H + 57, (int)(80.f * zCol / zDocs), 6, P::DOCGOLD);
        }

        // Exit hint
        txt.drawSm("Walk to [X] to advance zone", 600, GAME_H + 55, {60, 60, 70});
        txt.drawSm("CHRYSALIS: THE THINNING WORLD", 600, GAME_H + 35, {40, 40, 50});
    }

    void renderDialogue()
    {
        // Dark overlay
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 180);
        SDL_Rect ov{0, 0, SCR_W, SCR_H};
        SDL_RenderFillRect(ren, &ov);

        // Panel
        int pw = 680, ph = 420, px = (SCR_W - pw) / 2, py = (SCR_H - ph) / 2;
        fillRect(ren, px, py, pw, ph, {12, 12, 18});
        drawRect(ren, px, py, pw, ph, {70, 65, 80});
        fillRect(ren, px, py, pw, 3, {80, 60, 130}); // purple accent bar

        // Title
        fillRect(ren, px, py + 10, pw, 30, {18, 16, 25});
        txt.drawLg(dlgTitle, px + 16, py + 14, P::AMBER);

        // Body
        txt.drawWrapped(dlgBody, px + 16, py + 56, pw - 32, P::LIGHTGRAY, txt.fontMd, 20);

        // Dismiss hint
        txt.drawSm("[E] or [ENTER] to close", px + 16, py + ph - 24, P::GRAY);

        // Doc recovered header
        if (dlgDocId >= 0)
        {
            int col = 0;
            for (auto &d : docs)
                if (d.collected)
                    col++;
            txt.drawSm("DOCUMENT " + std::to_string(col) + "/8 COLLECTED", px + pw - 200, py + ph - 24, P::DOCGOLD);
        }
    }

    void renderJournal()
    {
        // Collect docs
        std::vector<Document *> collected;
        for (auto &d : docs)
            if (d.collected)
                collected.push_back(&d);

        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 200);
        SDL_Rect ov{0, 0, SCR_W, SCR_H};
        SDL_RenderFillRect(ren, &ov);

        int pw = 820, ph = 520, px = (SCR_W - pw) / 2, py = (SCR_H - ph) / 2;
        fillRect(ren, px, py, pw, ph, {10, 10, 14});
        drawRect(ren, px, py, pw, ph, {60, 55, 75});
        fillRect(ren, px, py, pw, 3, {50, 150, 140}); // teal

        txt.drawLg("OPERATIVE JOURNAL", px + 20, py + 14, P::TEAL);
        txt.drawMd(std::to_string(collected.size()) + "/" + std::to_string(TOTAL_DOCS) + " documents recovered",
                   px + 300, py + 16, P::GRAY);

        if (collected.empty())
        {
            txt.drawMd("No documents recovered yet.", px + 20, py + 80, P::GRAY);
        }
        else
        {
            // Sidebar list
            int listW = 220;
            fillRect(ren, px, py + 45, listW, ph - 45, {14, 14, 20});
            txt.drawSm("INDEX", px + 10, py + 52, P::GRAY);
            for (int i = 0; i < (int)collected.size(); i++)
            {
                bool active = (i == journalPage);
                if (active)
                    fillRect(ren, px, py + 70 + i * 28, listW, 26, {25, 22, 38});
                Col c = active ? P::AMBER : P::LIGHTGRAY;
                std::string label = "[" + std::to_string(i + 1) + "] " + collected[i]->title;
                if (label.size() > 28)
                    label = label.substr(0, 26) + "..";
                txt.drawSm(label, px + 10, py + 76 + i * 28, c);
            }

            // Content panel
            int cx = px + listW + 12, cw = pw - listW - 24;
            if (journalPage < (int)collected.size())
            {
                auto *d = collected[journalPage];
                fillRect(ren, cx - 4, py + 45, 3, ph - 45, {50, 45, 65});
                txt.drawMd(d->title, cx, py + 54, P::AMBER);
                fillRect(ren, cx, py + 76, cw, 1, {40, 38, 55});
                txt.drawWrapped(d->body, cx, py + 84, cw, P::LIGHTGRAY, txt.fontSm, 17);
            }
        }

        txt.drawSm("[TAB/ESC] close   [E/RIGHT] next   [LEFT] prev", px + 20, py + ph - 22, P::GRAY);
    }

    void renderTitle()
    {
        fillRect(ren, 0, 0, SCR_W, SCR_H, {6, 6, 10});

        // Logo decorative lines
        SDL_SetRenderDrawColor(ren, 80, 60, 120, 255);
        for (int i = 0; i < SCR_H; i += 40)
            SDL_RenderDrawLine(ren, 0, i, SCR_W, i);
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 180);
        SDL_Rect ov{0, 0, SCR_W, SCR_H};
        SDL_RenderFillRect(ren, &ov);

        // Chrysalis logo circle
        int cx2 = SCR_W / 2, cy2 = 200, r = 55;
        SDL_SetRenderDrawColor(ren, 90, 60, 140, 255);
        for (int i = 0; i < 360; i += 5)
        {
            float a1 = i * M_PI / 180, a2 = (i + 5) * M_PI / 180;
            SDL_RenderDrawLine(ren,
                               cx2 + (int)(cos(a1) * r), cy2 + (int)(sin(a1) * r),
                               cx2 + (int)(cos(a2) * r), cy2 + (int)(sin(a2) * r));
        }
        // Cross inside
        SDL_SetRenderDrawColor(ren, 110, 80, 170, 255);
        SDL_RenderDrawLine(ren, cx2 - r + 8, cy2, cx2 + r - 8, cy2);
        SDL_RenderDrawLine(ren, cx2, cy2 - r + 8, cx2, cy2 + r - 8);
        // Corner dots
        for (int i = 0; i < 4; i++)
        {
            float a = i * M_PI / 2;
            fillRect(ren, cx2 + (int)(cos(a) * (r - 4)) - 3, cy2 + (int)(sin(a) * (r - 4)) - 3, 6, 6, {140, 100, 200});
        }

        txt.drawCentredLg("CHRYSALIS", SCR_H / 2 - 60, P::WHITE);
        txt.drawCentredMd("THE  THINNING  WORLD", SCR_H / 2 - 28, {130, 110, 180});
        txt.drawCentredMd("A 2D STEALTH INVESTIGATION", SCR_H / 2 + 12, P::GRAY);

        fillRect(ren, SCR_W / 2 - 180, SCR_H / 2 + 70, 360, 2, {60, 50, 90});
        txt.drawCentredMd("Collect 8 intelligence documents.", SCR_H / 2 + 88, P::LIGHTGRAY);
        txt.drawCentredMd("Reach the ANIMUS coordinates.", SCR_H / 2 + 112, P::LIGHTGRAY);
        txt.drawCentredMd("Do not get caught.", SCR_H / 2 + 136, {200, 80, 80});

        // Controls list
        struct Ctrl
        {
            std::string key, desc;
        };
        std::vector<Ctrl> ctrls = {
            {"WASD", "Move"}, {"SHIFT", "Sprint (loud)"}, {"CTRL", "Crouch (silent)"}, {"E", "Interact / Pick up"}, {"TAB", "Journal"}, {"ESC", "Pause"}};
        int ybase = SCR_H / 2 + 180;
        for (int i = 0; i < (int)ctrls.size(); i++)
        {
            int xx = SCR_W / 2 - 200 + (i % 2) * 200;
            int yy = ybase + (i / 2) * 22;
            fillRect(ren, xx, yy, 52, 18, {30, 28, 40});
            txt.drawSm(ctrls[i].key, xx + 4, yy + 3, P::AMBER);
            txt.drawSm(ctrls[i].desc, xx + 58, yy + 3, P::LIGHTGRAY);
        }

        Uint32 t = SDL_GetTicks();
        float p = 0.7f + 0.3f * std::sin(t / 500.f);
        Col pc = {(Uint8)(180 * p), (Uint8)(220 * p), (Uint8)(255 * p)};
        txt.drawCentredMd("[ PRESS E OR ENTER TO BEGIN ]", SCR_H - 60, pc);

        txt.drawCentredMd("CHRYSALIS CORPORATION dissolved 2024  |  ANIMUS NETWORK status: UNKNOWN",
                          SCR_H - 26, {45, 40, 65});
    }

    void renderPause()
    {
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 160);
        SDL_Rect ov{0, 0, SCR_W, SCR_H};
        SDL_RenderFillRect(ren, &ov);

        int pw = 380, ph = 220, px = (SCR_W - pw) / 2, py = (SCR_H - ph) / 2;
        fillRect(ren, px, py, pw, ph, {12, 12, 18});
        drawRect(ren, px, py, pw, ph, {60, 55, 80});
        fillRect(ren, px, py, pw, 3, {80, 60, 130});
        txt.drawCentredLg("PAUSED", py + 30, P::WHITE);
        txt.drawCentredMd("Zone: " + std::string(ZONE_NAMES[player.zone]), py + 75, P::LIGHTGRAY);
        int col = 0;
        for (auto &d : docs)
            if (d.collected)
                col++;
        txt.drawCentredMd("Intel collected: " + std::to_string(col) + "/8", py + 100, P::DOCGOLD);
        txt.drawCentredMd("Lives remaining: " + std::to_string(player.lives), py + 125, P::BLUE);
        txt.drawCentredMd("[ESC] Resume", py + 160, P::GRAY);
    }

    void renderGameOver()
    {
        fillRect(ren, 0, 0, SCR_W, SCR_H, {8, 4, 6});

        txt.drawCentredLg("OPERATIVE CAPTURED", SCR_H / 2 - 80, P::DANGER);
        txt.drawCentredMd("Bureau 9 has disavowed all knowledge of your operation.", SCR_H / 2 - 30, P::LIGHTGRAY);
        txt.drawCentredMd("Caduceus Security Solutions has filed no official report.", SCR_H / 2 - 6, P::LIGHTGRAY);
        txt.drawCentredMd("Your name does not appear in any document.", SCR_H / 2 + 18, P::GRAY);
        txt.drawCentredMd("The ANIMUS Network remains unlocated.", SCR_H / 2 + 50, {100, 80, 120});
        txt.drawCentredMd("[ PRESS E TO TRY AGAIN ]", SCR_H / 2 + 120, P::AMBER);
    }

    void renderWin()
    {
        fillRect(ren, 0, 0, SCR_W, SCR_H, {4, 8, 10});

        // Teal accent
        fillRect(ren, 0, 0, SCR_W, 4, P::TEAL);
        fillRect(ren, 0, SCR_H - 4, SCR_W, 4, P::TEAL);

        txt.drawCentredLg("ANIMUS NETWORK LOCATED", SCR_H / 2 - 140, P::TEAL);
        fillRect(ren, SCR_W / 2 - 200, SCR_H / 2 - 108, 400, 1, {40, 80, 75});

        std::vector<std::string> lines = {
            "The coordinates have been transmitted to Bureau 9.",
            "Commander Adeyemi has dispatched a secure team.",
            "",
            "Inside ANIMUS: 3,847 extracted neural patterns.",
            "Status: active. Processing. Aware.",
            "",
            "Dr. Elias Morrow Vayne — pattern resident for 15 years —",
            "has been isolated. He is not cooperating.",
            "",
            "The question of whether the passengers are legally alive",
            "remains before the International Court of Justice.",
            "",
            "The Lethe Covenant has gone silent.",
            "VENN Consortium's lawyers have already filed.",
        };
        for (int i = 0; i < (int)lines.size(); i++)
            txt.drawCentredMd(lines[i], SCR_H / 2 - 80 + i * 22,
                              lines[i].empty() ? P::BLACK : (i < 2 ? P::WHITE : (i < 6 ? P::LIGHTGRAY : (i < 10 ? P::LIGHTGRAY : P::GRAY))));

        txt.drawCentredMd("MISSION COMPLETE  —  ALL 8 DOCUMENTS RECOVERED", SCR_H - 80, P::DOCGOLD);
        txt.drawCentredMd("[ PRESS E TO PLAY AGAIN ]", SCR_H - 50, P::GRAY);
    }

    void render(float dt)
    {
        setCol(ren, P::BLACK);
        SDL_RenderClear(ren);

        if (state == GS_TITLE)
        {
            renderTitle();
            return;
        }
        if (state == GS_GAMEOVER)
        {
            renderGameOver();
            return;
        }
        if (state == GS_WIN)
        {
            renderWin();
            return;
        }

        // World
        renderTiles();
        renderDetectionCones();
        renderDocuments();
        renderNPCs();
        renderPlayer();

        // HUD
        renderHUD();

        // Overlays
        if (state == GS_DIALOGUE)
            renderDialogue();
        else if (state == GS_JOURNAL)
            renderJournal();
        else if (state == GS_PAUSE)
            renderPause();
    }
};

// ─── Entry point ─────────────────────────────────────────────
int main(int, char **)
{
    Game game;
    if (!game.init())
    {
        std::cerr << "Failed to initialise game.\n";
        return 1;
    }
    game.run();
    TTF_Quit();
    SDL_Quit();
    return 0;
}