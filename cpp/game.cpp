#include "game.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <cctype>

namespace growlike {

namespace {

inline float clampf(float v, float lo, float hi) {
    return std::max(lo, std::min(hi, v));
}

} // namespace

Game::Game() {
    layout();
    net_.init();
    net_.connect(); // stub connect
}

void Game::setRenderSize(int w, int h) {
    renderW_ = w;
    renderH_ = h;
    layout();
}

void Game::setButtons(int /*mask*/) {
    // Not used — we handle raw taps
}

void Game::tap(float x, float y) {
    handleTap(x, y);
}

void Game::update(float dtSeconds) {
    time_ += dtSeconds;
    updateTransition(dtSeconds);
    if (statusT_ > 0) statusT_ -= dtSeconds;
}

void Game::render(uint32_t* pixels, int width, int height) {
    // Clear background
    clear(pixels, width, height, C_BG);

    if (sliding_) {
        float offsetFrom, offsetTo;
        applyTransitionOffset(offsetFrom, offsetTo);

        // Draw outgoing screen
        switch (slideFrom_) {
            case Screen::MainMenu: drawMainMenu(pixels, width, height, offsetFrom); break;
            case Screen::Login:    drawLogin(pixels, width, height, offsetFrom); break;
            case Screen::WorldMenu:drawWorldMenu(pixels, width, height, offsetFrom); break;
            default: break;
        }
        // Draw incoming screen
        switch (slideTo_) {
            case Screen::MainMenu: drawMainMenu(pixels, width, height, offsetTo); break;
            case Screen::Login:    drawLogin(pixels, width, height, offsetTo); break;
            case Screen::WorldMenu:drawWorldMenu(pixels, width, height, offsetTo); break;
            default: break;
        }
    } else {
        // Normal single-screen draw
        switch (screen_) {
            case Screen::MainMenu: drawMainMenu(pixels, width, height, 0); break;
            case Screen::Login:    drawLogin(pixels, width, height, 0); break;
            case Screen::WorldMenu:drawWorldMenu(pixels, width, height, 0); break;
            default: break;
        }
    }
}

int Game::pollSoundEvent() {
    if (!soundQueue_.empty()) {
        int ev = soundQueue_.front();
        soundQueue_.erase(soundQueue_.begin());
        return ev;
    }
    return -1;
}

// ========================================================================
// Layout
// ========================================================================
void Game::layout() {
    float cx = renderW_ * 0.5f;
    float cy = renderH_ * 0.5f;

    // Main Menu
    float btnW = 280, btnH = 64;
    float startY = cy - 60;
    btnPlay_     = {cx - btnW*0.5f, startY, btnW, btnH, "PLAY", 1};
    btnSettings_ = {cx - btnW*0.5f, startY + 80, btnW, btnH, "SETTINGS", 2};
    btnCredits_  = {cx - btnW*0.5f, startY + 160, btnW, btnH, "CREDITS", 3};

    // Login
    float loginCx = cx;
    float loginCy = cy - 20;
    btnGuest_   = {loginCx - 160, loginCy - 40, 140, 48, "GUEST", 10};
    btnUser_    = {loginCx + 20,  loginCy - 40, 140, 48, "USER", 11};
    btnUsername_ = {loginCx - 160, loginCy + 20, 320, 48, "", 12};
    btnPassword_ = {loginCx - 160, loginCy + 80, 320, 48, "", 13};
    btnBack_    = {24.0f, renderH_ - 72.0f, 120.0f, 48.0f, "BACK", 20};
    btnLogin_   = {renderW_ - 144.0f, renderH_ - 72.0f, 120.0f, 48.0f, "LOGIN", 21};

    // World Menu
    // Back button at bottom left
    btnBack_ = {24.0f, renderH_ - 72.0f, 120.0f, 48.0f, "BACK", 20};
    // Enter button at bottom right
    btnWorldEnter_ = {renderW_ - 144.0f, renderH_ - 72.0f, 120.0f, 48.0f, "ENTER", 31};

    // Demo worlds (will be populated from network on login)
    if (worlds_.empty()) {
        // Will be filled after successful login via net_.fetchWorlds()
    }
    worldBtns_.clear();
    // Horizontal layout: start at left margin, center vertically below input
    float wx = 40; // left margin
    float wy = 180; // below create world input (which is at y=90 + 48 = 138)
    float wBtnW = 200, wBtnH = 52;
    float gap = 16;
    for (size_t i = 0; i < worlds_.size(); ++i) {
        if (i < 4) { // show first 4 horizontally
            worldBtns_.push_back({wx, wy, wBtnW, wBtnH, "", int(40 + i)});
            wx += wBtnW + gap;
        }
    }
}

// ========================================================================
// Input Handling
// ========================================================================
bool Game::hitButton(const Button& b, float x, float y) {
    return x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h;
}

void Game::handleTap(float x, float y) {
    if (sliding_) return; // ignore during transition

    const Button* hit = nullptr;
    switch (screen_) {
        case Screen::MainMenu: {
            if (hitButton(btnPlay_, x, y)) hit = &btnPlay_;
            else if (hitButton(btnSettings_, x, y)) hit = &btnSettings_;
            else if (hitButton(btnCredits_, x, y)) hit = &btnCredits_;
            if (hit) onMainMenuTap(*hit);
            break;
        }
        case Screen::Login: {
            if (hitButton(btnGuest_, x, y)) hit = &btnGuest_;
            else if (hitButton(btnUser_, x, y)) hit = &btnUser_;
            else if (hitButton(btnUsername_, x, y)) hit = &btnUsername_;
            else if (hitButton(btnPassword_, x, y)) hit = &btnPassword_;
            else if (hitButton(btnBack_, x, y)) hit = &btnBack_;
            else if (hitButton(btnLogin_, x, y)) hit = &btnLogin_;
            if (hit) onLoginTap(*hit);
            break;
        }
        case Screen::WorldMenu: {
            // Check world name input box (center)
            float cx = renderW_ * 0.5f;
            float boxW = 320, boxH = 48;
            float boxX = cx - boxW * 0.5f;
            float boxY = 90;
            if (x >= boxX && x < boxX + boxW && y >= boxY && y < boxY + boxH) {
                worldNameFocus_ = true;
                soundQueue_.push_back(int(SoundEvent::Click));
            } else {
                worldNameFocus_ = false;
                // Check Back button
                if (hitButton(btnBack_, x, y)) hit = &btnBack_;
                // Check Enter button
                else if (hitButton(btnWorldEnter_, x, y)) hit = &btnWorldEnter_;
                else {
                    for (auto& b : worldBtns_) {
                        if (hitButton(b, x, y)) { hit = &b; break; }
                    }
                }
                if (hit) onWorldMenuTap(*hit);
            }
            break;
        }
        default: break;
    }
}

void Game::onMainMenuTap(const Button& b) {
    soundQueue_.push_back(int(SoundEvent::Click));
    if (b.id == 1) { // PLAY
        startTransition(Screen::MainMenu, Screen::Login);
    } else if (b.id == 2) { // SETTINGS
        statusMsg_ = "Settings coming soon!";
        statusT_ = 2.0f;
    } else if (b.id == 3) { // CREDITS
        statusMsg_ = "GrowLike by You • Built with AndroidHarness";
        statusT_ = 3.0f;
    }
}

void Game::onLoginTap(const Button& b) {
    soundQueue_.push_back(int(SoundEvent::Click));
    if (b.id == 10) { // GUEST
        loginAsGuest_ = true;
        std::strcpy(username_, "Guest");
        password_[0] = '\0';
        usernameFocus_ = false;
        layout();
    } else if (b.id == 11) { // USER
        loginAsGuest_ = false;
        if (std::strcmp(username_, "Guest") == 0) {
            std::strcpy(username_, "Player1");
        }
        usernameFocus_ = true;
        layout();
    } else if (b.id == 12) { // USERNAME field
        usernameFocus_ = true;
        // In a real app: show soft keyboard. Here just focus.
    } else if (b.id == 13) { // PASSWORD field
        usernameFocus_ = false;
        // In a real app: show soft keyboard for password.
    } else if (b.id == 20) { // BACK
        startTransition(Screen::Login, Screen::MainMenu);
    } else if (b.id == 21) { // LOGIN
        // Attempt login via network stub
        auto res = net_.login(username_, password_, loginAsGuest_);
        if (res.ok) {
            statusMsg_ = res.msg;
            statusT_ = 2.0f;
            // Fetch worlds
            auto wr = net_.fetchWorlds(worlds_);
            if (wr.ok) {
                layout(); // rebuild world buttons
            }
            startTransition(Screen::Login, Screen::WorldMenu);
        } else {
            statusMsg_ = "Login failed: " + res.msg;
            statusT_ = 2.0f;
            soundQueue_.push_back(int(SoundEvent::Fail));
        }
    }
}

void Game::onWorldMenuTap(const Button& b) {
    soundQueue_.push_back(int(SoundEvent::Click));
    if (b.id == 31) { // ENTER - create or join world with entered name
        if (worldName_[0] != '\0') {
            // Check if world exists
            bool exists = false;
            for (const auto& w : worlds_) {
                if (w.name == worldName_) { exists = true; break; }
            }
            if (exists) {
                auto res = net_.joinWorld(worldName_);
                if (res.ok) {
                    statusMsg_ = res.msg;
                    statusT_ = 2.0f;
                } else {
                    statusMsg_ = "Join failed: " + res.msg;
                    statusT_ = 2.0f;
                    soundQueue_.push_back(int(SoundEvent::Fail));
                }
            } else {
                auto res = net_.createWorld(worldName_, false);
                if (res.ok) {
                    statusMsg_ = res.msg;
                    statusT_ = 2.0f;
                    net_.fetchWorlds(worlds_);
                    layout();
                } else {
                    statusMsg_ = "Create failed: " + res.msg;
                    statusT_ = 2.0f;
                    soundQueue_.push_back(int(SoundEvent::Fail));
                }
            }
        } else {
            statusMsg_ = "Enter a world name first";
            statusT_ = 1.5f;
            soundQueue_.push_back(int(SoundEvent::Fail));
        }
    } else if (b.id == 12) { // World name input field (reuse id 12 for focus)
        worldNameFocus_ = true;
    } else if (b.id == 20) { // BACK
        startTransition(Screen::WorldMenu, Screen::Login);
    } else if (b.id >= 40 && b.id < 50) { // Join existing world
        size_t idx = b.id - 40;
        if (idx < worlds_.size()) {
            // Pre-fill the name and join
            std::strncpy(worldName_, worlds_[idx].name.c_str(), 16);
            worldName_[16] = '\0';
            auto res = net_.joinWorld(worlds_[idx].name);
            if (res.ok) {
                statusMsg_ = res.msg;
                statusT_ = 2.0f;
            } else {
                statusMsg_ = "Join failed: " + res.msg;
                statusT_ = 2.0f;
                soundQueue_.push_back(int(SoundEvent::Fail));
            }
        }
    }
}

// ========================================================================
// Transitions
// ========================================================================
void Game::startTransition(Screen from, Screen to) {
    slideFrom_ = from;
    slideTo_ = to;
    slideP_ = 0;
    sliding_ = true;
    screen_ = to; // logical target immediately for layout purposes
    layout(); // ensure target screen buttons laid out
}

void Game::updateTransition(float dt) {
    if (!sliding_) return;
    slideP_ += dt / kSlideDur;
    if (slideP_ >= 1.0f) {
        slideP_ = 1.0f;
        sliding_ = false;
        // screen_ already set to slideTo_
    }
}

void Game::applyTransitionOffset(float& outOffsetFrom, float& outOffsetTo) const {
    // Outgoing screen slides left (negative X), incoming slides in from right (positive X)
    float p = slideP_;
    outOffsetFrom = -renderW_ * p;
    outOffsetTo   =  renderW_ * (1.0f - p);
}

// ========================================================================
// Drawing Primitives
// ========================================================================
void Game::clear(uint32_t* p, int w, int h, uint32_t c) {
    std::fill(p, p + size_t(w) * h, c);
}

void Game::blendPx(uint32_t* p, int w, int h, int x, int y, uint32_t c) {
    if (x < 0 || x >= w || y < 0 || y >= h) return;
    uint32_t dst = p[y * w + x];
    int dr = (dst >> 16) & 0xFF;
    int dg = (dst >> 8) & 0xFF;
    int db = dst & 0xFF;
    int sr = (c >> 16) & 0xFF;
    int sg = (c >> 8) & 0xFF;
    int sb = c & 0xFF;
    int sa = (c >> 24) & 0xFF;
    if (sa == 0) return;
    if (sa == 255) { p[y * w + x] = c; return; }
    int ia = 255 - sa;
    int r = (sr * sa + dr * ia) >> 8;
    int g = (sg * sa + dg * ia) >> 8;
    int b = (sb * sa + db * ia) >> 8;
    p[y * w + x] = 0xFF000000u | (r << 16) | (g << 8) | b;
}

void Game::fillRect(uint32_t* p, int w, int h, float x, float y, float rw, float rh, uint32_t argb, float alpha) const {
    if (alpha <= 0) return;
    uint32_t c = argb;
    if (alpha < 1.0f) {
        int a = int(alpha * 255);
        c = (c & 0x00FFFFFF) | (uint32_t(a) << 24);
    }
    int ix0 = int(std::floor(x));
    int iy0 = int(std::floor(y));
    int ix1 = int(std::ceil(x + rw));
    int iy1 = int(std::ceil(y + rh));
    ix0 = clampf(ix0, 0, w); iy0 = clampf(iy0, 0, h);
    ix1 = clampf(ix1, 0, w); iy1 = clampf(iy1, 0, h);
    for (int yy = iy0; yy < iy1; ++yy) {
        uint32_t* row = p + size_t(yy) * w;
        for (int xx = ix0; xx < ix1; ++xx) {
            row[xx] = c;
        }
    }
}

void Game::fillRectRounded(uint32_t* p, int w, int h, float x, float y, float rw, float rh, uint32_t argb, float radius, float alpha) {
    if (alpha <= 0) return;
    uint32_t c = argb;
    if (alpha < 1.0f) {
        int a = int(alpha * 255);
        c = (c & 0x00FFFFFF) | (uint32_t(a) << 24);
    }
    int ix0 = int(std::floor(x));
    int iy0 = int(std::floor(y));
    int ix1 = int(std::ceil(x + rw));
    int iy1 = int(std::ceil(y + rh));
    ix0 = clampf(ix0, 0, w); iy0 = clampf(iy0, 0, h);
    ix1 = clampf(ix1, 0, w); iy1 = clampf(iy1, 0, h);
    float rr = radius * radius;
    for (int yy = iy0; yy < iy1; ++yy) {
        float dy = (yy + 0.5f) - (y + 0.5f);
        uint32_t* row = p + size_t(yy) * w;
        for (int xx = ix0; xx < ix1; ++xx) {
            float dx = (xx + 0.5f) - (x + 0.5f);
            // Check corner distances
            bool inRect = true;
            if (dx < radius && dy < radius) {
                if (dx*dx + dy*dy > rr) inRect = false;
            } else if (dx > rw - radius && dy < radius) {
                float dx2 = dx - (rw - radius);
                if (dx2*dx2 + dy*dy > rr) inRect = false;
            } else if (dx < radius && dy > rh - radius) {
                float dy2 = dy - (rh - radius);
                if (dx*dx + dy2*dy2 > rr) inRect = false;
            } else if (dx > rw - radius && dy > rh - radius) {
                float dx2 = dx - (rw - radius);
                float dy2 = dy - (rh - radius);
                if (dx2*dx2 + dy2*dy2 > rr) inRect = false;
            }
            if (inRect) row[xx] = c;
        }
    }
}

void Game::drawButton(uint32_t* p, int w, int h, const Button& b, float offsetX) {
    float x = b.x + offsetX;
    float y = b.y;
    uint32_t fill = b.hot ? C_BUTTON_H : C_BUTTON;
    fillRectRounded(p, w, h, x, y, b.w, b.h, fill, 8.0f);
    // Border
    fillRect(p, w, h, x, y, b.w, 2, C_ACCENT2, 0.6f);
    fillRect(p, w, h, x, y + b.h - 2, b.w, 2, C_ACCENT2, 0.3f);
    // Label
    drawTextCentered(p, w, h, b.label, x + b.w * 0.5f, y + (b.h - 18) * 0.5f, 1.6f, C_TEXT);
}

void Game::drawChar(uint32_t* p, int w, int h, char ch, float x, float y, float scale, uint32_t color) const {
    unsigned char uch = static_cast<unsigned char>(ch);
    if (uch < 32 || uch > 126) uch = 32;
    // Map lowercase to uppercase
    if (uch >= 'a' && uch <= 'z') uch = uch - 'a' + 'A';
    int idx = uch - 32;
    const uint8_t* col = kFont[idx];
    float cw = 5.0f * scale;
    float ch_h = 7.0f * scale;
    for (int cx = 0; cx < 5; ++cx) {
        uint8_t bits = col[cx];
        for (int ry = 0; ry < 7; ++ry) {
            if (bits & (1u << ry)) {
                fillRect(p, w, h,
                         x + cx * scale, y + ry * scale,
                         scale, scale, color, 1.0f);
            }
        }
    }
}

void Game::drawText(uint32_t* p, int w, int h, const char* text, float x, float y, float scale, uint32_t color) {
    float cx = x;
    for (const char* s = text; *s; ++s) {
        drawChar(p, w, h, *s, cx, y, scale, color);
        cx += 6.0f * scale; // 5px + 1px spacing
    }
}

void Game::drawTextCentered(uint32_t* p, int w, int h, const char* text, float centerX, float y, float scale, uint32_t color) {
    int len = 0;
    for (const char* s = text; *s; ++s) ++len;
    float tw = len * 6.0f * scale;
    drawText(p, w, h, text, centerX - tw * 0.5f, y, scale, color);
}

// ========================================================================
// Screen Drawing
// ========================================================================
void Game::drawMainMenu(uint32_t* p, int w, int h, float offsetX) {
    float cx = w * 0.5f + offsetX;
    // Title
    drawTextCentered(p, w, h, "GROWLIKE", cx, 80, 3.5f, C_ACCENT);
    drawTextCentered(p, w, h, "A Growtopia-Inspired Sandbox", cx, 140, 1.2f, C_TEXT_DIM);

    // Buttons
    btnPlay_.hot = false; btnSettings_.hot = false; btnCredits_.hot = false;
    // Hot state could be tracked via touch move; skipped for simplicity
    drawButton(p, w, h, btnPlay_, offsetX);
    drawButton(p, w, h, btnSettings_, offsetX);
    drawButton(p, w, h, btnCredits_, offsetX);

    // Footer
    drawTextCentered(p, w, h, "Tap PLAY to start", cx, h - 40, 1.0f, C_TEXT_DIM);
}

void Game::drawLogin(uint32_t* p, int w, int h, float offsetX) {
    float cx = w * 0.5f + offsetX;
    float cy = h * 0.5f - 20;

    // Title
    drawTextCentered(p, w, h, "LOGIN", cx, 60, 2.8f, C_ACCENT);

    // Toggle label
    drawText(p, w, h, "LOG IN AS:", cx - 160, cy - 90, 1.2f, C_TEXT_DIM);

    // Toggle buttons
    btnGuest_.hot = loginAsGuest_;
    btnUser_.hot = !loginAsGuest_;
    uint32_t guestFill = loginAsGuest_ ? C_TOGGLE_ON : C_TOGGLE_OFF;
    uint32_t userFill  = !loginAsGuest_ ? C_TOGGLE_ON : C_TOGGLE_OFF;

    // Draw toggle pills manually for custom colors
    auto drawPill = [&](const Button& b, uint32_t fill, const char* label, bool active) {
        float x = b.x + offsetX, y = b.y;
        fillRectRounded(p, w, h, x, y, b.w, b.h, fill, b.h * 0.5f);
        drawTextCentered(p, w, h, label, x + b.w * 0.5f, y + (b.h - 16) * 0.5f, 1.4f, C_TEXT);
    };
    drawPill(btnGuest_, guestFill, "GUEST", loginAsGuest_);
    drawPill(btnUser_, userFill, "USER", !loginAsGuest_);

    // Username / Password fields
    if (!loginAsGuest_) {
        drawText(p, w, h, "USERNAME", cx - 160, cy + 5, 1.0f, C_TEXT_DIM);
        fillRectRounded(p, w, h, btnUsername_.x + offsetX, btnUsername_.y, btnUsername_.w, btnUsername_.h, C_PANEL, 6.0f);
        drawText(p, w, h, username_, btnUsername_.x + offsetX + 12, btnUsername_.y + 12, 1.4f, C_TEXT);
        // Cursor blink
        if (usernameFocus_ && int(time_ * 2) % 2 == 0) {
            float tw = 0; for (const char* s = username_; *s; ++s) tw += 6.0f * 1.4f;
            fillRect(p, w, h, btnUsername_.x + offsetX + 12 + tw, btnUsername_.y + 10, 2, 28, C_ACCENT, 1.0f);
        }

        drawText(p, w, h, "PASSWORD", cx - 160, cy + 65, 1.0f, C_TEXT_DIM);
        fillRectRounded(p, w, h, btnPassword_.x + offsetX, btnPassword_.y, btnPassword_.w, btnPassword_.h, C_PANEL, 6.0f);
        // Show dots
        int plen = int(std::strlen(password_));
        char dots[32]; for (int i=0;i<plen;i++) dots[i]='*'; dots[plen]='\0';
        drawText(p, w, h, dots, btnPassword_.x + offsetX + 12, btnPassword_.y + 12, 1.4f, C_TEXT);
    } else {
        // Guest mode: show info
        drawTextCentered(p, w, h, "Tap GUEST or USER to choose", cx, cy + 40, 1.2f, C_TEXT_DIM);
        drawTextCentered(p, w, h, "Guest auto-logs as \"Guest\"", cx, cy + 70, 1.0f, C_TEXT_DIM);
    }

    // Status message
    if (statusT_ > 0) {
        drawTextCentered(p, w, h, statusMsg_.c_str(), cx, cy + 130, 1.1f, C_ACCENT2);
    }

    // Bottom buttons
    drawButton(p, w, h, btnBack_, offsetX);
    drawButton(p, w, h, btnLogin_, offsetX);
}

void Game::drawWorldMenu(uint32_t* p, int w, int h, float offsetX) {
    float cx = w * 0.5f + offsetX;

    // Create World section at center (no title)
    float inputY = 90;
    drawTextCentered(p, w, h, "Create World:", cx, inputY - 30, 1.4f, C_TEXT_DIM);

    // Input box
    float boxW = 320, boxH = 48;
    float boxX = cx - boxW * 0.5f + offsetX;
    fillRectRounded(p, w, h, boxX, inputY, boxW, boxH, C_PANEL, 6.0f);
    // Border highlight if focused
    if (worldNameFocus_) {
        fillRect(p, w, h, boxX, inputY, boxW, 2, C_ACCENT, 0.8f);
        fillRect(p, w, h, boxX, inputY + boxH - 2, boxW, 2, C_ACCENT, 0.5f);
    }
    // Draw world name text
    drawText(p, w, h, worldName_, boxX + 12, inputY + 12, 1.4f, C_TEXT);
    // Cursor blink
    if (worldNameFocus_ && int(time_ * 2) % 2 == 0) {
        float tw = 0; for (const char* s = worldName_; *s; ++s) tw += 6.0f * 1.4f;
        fillRect(p, w, h, boxX + 12 + tw, inputY + 10, 2, 28, C_ACCENT, 1.0f);
    }

    // World list (horizontal)
    for (size_t i = 0; i < worldBtns_.size(); ++i) {
        const World& world = worlds_[i];
        Button& b = worldBtns_[i];
        // Update label
        char label[64];
        std::snprintf(label, sizeof(label), "%s  (%d players)%s", world.name.c_str(), world.players, world.isPrivate ? " 🔒" : "");
        b.label = label; // note: this is a pointer to local buffer — ok for immediate draw
        drawButton(p, w, h, b, offsetX);
    }

    // Status
    if (statusT_ > 0) {
        drawTextCentered(p, w, h, statusMsg_.c_str(), cx, h - 110, 1.1f, C_ACCENT2);
    }

    // Bottom buttons: Back (left), Enter (right)
    drawButton(p, w, h, btnBack_, offsetX);
    drawButton(p, w, h, btnWorldEnter_, offsetX);
}

} // namespace growlike
