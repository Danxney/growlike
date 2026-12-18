#pragma once

#include <cstdint>
#include <vector>
#include <string>
#include <array>

namespace growlike {

// Screen dimensions (logical; surface can be any size)
constexpr int kBaseW = 960;
constexpr int kBaseH = 540;

// Screen states
enum class Screen : int {
    MainMenu = 0,
    Login = 1,
    WorldMenu = 2,
    Playing = 3,
};

// Sound events (stub; can be wired to Java SoundPool)
enum class SoundEvent : int {
    Click = 0,
    Fail = 1,
};

// Button bitmask (not used; we forward raw taps to C++)
constexpr int kBtnBack = 1;
constexpr int kBtnLogin = 2;

// World entry
struct World {
    std::string name;
    int players = 0;
    bool isPrivate = false;
};

// Simple network stub — replace with real sockets / WebSocket when desired.
// All methods are synchronous stubs that log and return success.
// User can extend this with actual internet code.
class Network {
public:
    struct Result { bool ok; std::string msg; };

    // Called once at startup
    void init() {}

    // Attempt to connect to master server
    Result connect() {
        return {true, "Connected to master server (stub)"};
    }

    // Login as guest or registered user
    Result login(const std::string& username, const std::string& password, bool asGuest) {
        if (asGuest) return {true, "Logged in as guest: " + username};
        return {true, "Logged in as user: " + username};
    }

    // Fetch list of joinable worlds
    Result fetchWorlds(std::vector<World>& out) {
        // Demo worlds
        out = {
            {"MEADOW", 12, false},
            {"PEAKS", 5, false},
            {"LAVA", 23, false},
            {"OCEAN", 8, true},
            {"FOREST", 19, false},
            {"SNOW", 3, false},
            {"DESERT", 11, false},
            {"CAVE", 7, false},
            {"SKY", 15, false},
            {"CASTLE", 4, true}
        };
        return {true, "Fetched " + std::to_string(out.size()) + " worlds"};
    }

    // Create a new world
    Result createWorld(const std::string& name, bool isPrivate) {
        return {true, "Created world '" + name + "' (" + (isPrivate ? "private" : "public") + ")"};
    }

    // Join an existing world
    Result joinWorld(const std::string& name) {
        return {true, "Joining world: " + name};
    }
};

// Button descriptor
struct Button {
    float x = 0, y = 0, w = 0, h = 0;
    const char* label = "";
    int id = 0;
    bool hot = false;
};

// 5x7 bitmap font (ASCII 32..126). Columns left->right, bits 0..6 = rows top->bottom.
static const uint8_t kFont[95][5] = {
    // 32 ' '
    {0,0,0,0,0},
    // 33 '!'
    {0,0,0x7F,0,0x40},
    // 34 '"'
    {0,0,0,0,0},
    // 35 '#'
    {0,0,0,0,0},
    // 36 '$'
    {0,0,0,0,0},
    // 37 '%'
    {0,0,0,0,0},
    // 38 '&'
    {0,0,0,0,0},
    // 39 '''
    {0x40,0x20,0x10,0,0},
    // 40 '('
    {0x1C,0x22,0x41,0,0},
    // 41 ')'
    {0,0x41,0x22,0x1C,0},
    // 42 '*'
    {0,0,0,0,0},
    // 43 '+'
    {0,0,0,0,0},
    // 44 ','
    {0x40,0x20,0x10,0,0},
    // 45 '-'
    {0,0,0x08,0,0},
    // 46 '.'
    {0,0,0x10,0,0},
    // 47 '/'
    {0x10,0x08,0x04,0x02,0x01},
    // 48 '0'
    {0x3E,0x41,0x41,0x41,0x3E},
    // 49 '1'
    {0x40,0x42,0x7F,0,0},
    // 50 '2'
    {0x42,0x61,0x51,0x49,0x47},
    // 51 '3'
    {0x62,0x49,0x49,0x41,0x7F},
    // 52 '4'
    {0x18,0x14,0x1F,0x7F,0},
    // 53 '5'
    {0x3F,0x49,0x49,0x09,0x35},
    // 54 '6'
    {0x7E,0x49,0x49,0x69,0x7E},
    // 55 '7'
    {0x01,0x71,0x09,0x05,0x03},
    // 56 '8'
    {0x7E,0x49,0x49,0x49,0x7E},
    // 57 '9'
    {0x7E,0x49,0x49,0x7F,0x7F},
    // 58 ':'
    {0,0,0x12,0,0},
    // 59 ';'
    {0,0,0,0,0},
    // 60 '<'
    {0,0,0,0,0},
    // 61 '='
    {0,0,0,0,0},
    // 62 '>'
    {0,0,0,0,0},
    // 63 '?'
    {0x02,0x11,0x55,0x03,0x03},
    // 64 '@'
    {0x7E,0x55,0x55,0x55,0x7E},
    // 65 'A'
    {0x78,0x0E,0x09,0x0E,0x78},
    // 66 'B'
    {0x7F,0x49,0x49,0x49,0x7F},
    // 67 'C'
    {0x41,0x7F,0x7F,0x7F,0x41},
    // 68 'D'
    {0x7F,0x41,0x41,0x41,0x7F},
    // 69 'E'
    {0x7F,0x49,0x49,0x49,0x7F},
    // 70 'F'
    {0x7F,0x09,0x09,0x09,0x01},
    // 71 'G'
    {0x41,0x7F,0x49,0x79,0x41},
    // 72 'H'
    {0x7F,0x08,0x08,0x08,0x7F},
    // 73 'I'
    {0x41,0x41,0x7F,0x41,0x41},
    // 74 'J'
    {0x70,0x40,0x7F,0x40,0x3F},
    // 75 'K'
    {0x7F,0x49,0x5D,0x22,0x41},
    // 76 'L'
    {0x7F,0x40,0x40,0x40,0x40},
    // 77 'M'
    {0x7F,0x43,0x55,0x43,0x7F},
    // 78 'N'
    {0x7F,0x08,0x04,0x02,0x7F},
    // 79 'O'
    {0x41,0x7F,0x7F,0x7F,0x41},
    // 80 'P'
    {0x7F,0x09,0x09,0x09,0x09},
    // 81 'Q'
    {0x41,0x7F,0x5D,0x45,0x7F},
    // 82 'R'
    {0x7F,0x09,0x1D,0x29,0x7F},
    // 83 'S'
    {0x27,0x49,0x49,0x49,0x71},
    // 84 'T'
    {0x01,0x01,0x7F,0x01,0x01},
    // 85 'U'
    {0x3F,0x7F,0x7F,0x7F,0x3F},
    // 86 'V'
    {0x0F,0x1F,0x70,0x1F,0x0F},
    // 87 'W'
    {0x7F,0x7F,0x7C,0x7C,0x7F},
    // 88 'X'
    {0x41,0x2B,0x14,0x2B,0x41},
    // 89 'Y'
    {0x01,0x03,0x7F,0x03,0x01},
    // 90 'Z'
    {0x61,0x51,0x49,0x45,0x7F},
    // 91 '['
    {0,0,0,0,0},
    // 92 '\'
    {0,0,0,0,0},
    // 93 ']'
    {0,0,0,0,0},
    // 94 '^'
    {0,0,0,0,0},
    // 95 '_'
    {0,0,0,0,0x7F},
    // 96 '`'
    {0,0,0,0,0},
    // 97-122 a-z (mapped to uppercase in drawChar)
    {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0},
    {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0},
    {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0},
    {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0},
    {0,0,0,0,0},
    // 123 '{'
    {0,0,0,0,0},
    // 124 '|'
    {0,0,0,0,0},
    // 125 '}'
    {0,0,0,0,0},
    // 126 '~'
    {0,0,0,0,0}
};

// Colors (0xAARRGGBB)
constexpr uint32_t argb(int r,int g,int b){ return 0xFF000000u | (uint32_t(r)<<16)|(uint32_t(g)<<8)|uint32_t(b); }
constexpr uint32_t C_BG       = argb( 20, 34, 48);
constexpr uint32_t C_PANEL    = argb( 38, 56, 72);
constexpr uint32_t C_BUTTON   = argb( 52, 90, 110);
constexpr uint32_t C_BUTTON_H = argb( 80, 130, 160);
constexpr uint32_t C_TEXT     = argb(235, 240, 245);
constexpr uint32_t C_TEXT_DIM = argb(150, 170, 185);
constexpr uint32_t C_ACCENT   = argb( 90, 200, 150);
constexpr uint32_t C_ACCENT2  = argb(255, 180, 90);
constexpr uint32_t C_TOGGLE_ON  = argb( 60, 160, 120);
constexpr uint32_t C_TOGGLE_OFF = argb( 90, 110, 130);

class Game {
public:
    Game();
    void setRenderSize(int w, int h);
    void setButtons(int mask); // unused (tap-only)
    void tap(float x, float y); // screen-space tap
    void update(float dtSeconds);
    void render(uint32_t* pixels, int width, int height);

    [[nodiscard]] Screen screen() const { return screen_; }
    [[nodiscard]] int pollSoundEvent();

private:
    // Layout recompute on resize
    void layout();

    // Input handling
    void handleTap(float x, float y);
    bool hitButton(const Button& b, float x, float y);
    void onMainMenuTap(const Button& b);
    void onLoginTap(const Button& b);
    void onWorldMenuTap(const Button& b);

    // Drawing
    void clear(uint32_t* p, int w, int h, uint32_t c);
    static void blendPx(uint32_t* p, int w, int h, int x, int y, uint32_t c);
    void fillRect(uint32_t* p, int w, int h, float x, float y, float rw, float rh, uint32_t argb, float alpha = 1.0f) const;
    void fillRectRounded(uint32_t* p, int w, int h, float x, float y, float rw, float rh, uint32_t argb, float radius, float alpha = 1.0f);
    void drawButton(uint32_t* p, int w, int h, const Button& b, float offsetX = 0);
    void drawText(uint32_t* p, int w, int h, const char* text, float x, float y, float scale, uint32_t color);
    void drawTextCentered(uint32_t* p, int w, int h, const char* text, float cx, float y, float scale, uint32_t color);
    void drawChar(uint32_t* p, int w, int h, char ch, float x, float y, float scale, uint32_t color) const;

    // Screen draw
    void drawMainMenu(uint32_t* p, int w, int h, float offsetX);
    void drawLogin(uint32_t* p, int w, int h, float offsetX);
    void drawWorldMenu(uint32_t* p, int w, int h, float offsetX);

    // Slide transition
    void startTransition(Screen from, Screen to);
    void updateTransition(float dt);
    void applyTransitionOffset(float& outOffsetFrom, float& outOffsetTo) const;

    // Network
    Network net_;

    // State
    Screen screen_ = Screen::MainMenu;
    int renderW_ = kBaseW;
    int renderH_ = kBaseH;
    float time_ = 0;

    // Transition
    bool sliding_ = false;
    Screen slideFrom_ = Screen::MainMenu;
    Screen slideTo_ = Screen::MainMenu;
    float slideP_ = 0; // 0..1
    constexpr static float kSlideDur = 0.35f;

    // Login data
    bool loginAsGuest_ = true;
    char username_[32] = "Player1";
    char password_[32] = "";
    bool usernameFocus_ = false;
    std::string statusMsg_;
    float statusT_ = 0;

    // Worlds
    std::vector<World> worlds_;
    int worldScroll_ = 0;

    // Create world input
    char worldName_[17] = "";
    bool worldNameFocus_ = false;

    // UI buttons (per screen)
    Button btnPlay_, btnSettings_, btnCredits_;
    Button btnGuest_, btnUser_;
    Button btnUsername_, btnPassword_;
    Button btnBack_, btnLogin_;
    Button btnWorldEnter_;   // "Enter" button at bottom right
    std::vector<Button> worldBtns_;

    // Sound queue
    std::vector<int> soundQueue_;
};

} // namespace growlike
