// The trainer memory screen's window (memory_screen.c keeps its state and publishes what it shows): drawn by ImGui
// over the tournament menus, in the game's own 640 x 480 stage coordinates scaled to the picture. Closed, only a hint
// shows in the bottom right corner; open, a window lists the cup's trainers on the left and the highlighted one's
// team on the right: its picture and name, then each Pokémon's icon, name, level, speed estimate and the moves seen.
// It expands from its middle, then its contents fade in (hu_window_anim, as the game's windows do).
//
// ImGui draws on top of each finished frame and never into the game's frame buffer, so nothing it covers stays
// behind when it closes (the menu's header, drawn once by the game, included), and its text comes from the overlay
// font, built with the atlas before the first frame (no glyphs to build when it first opens).
#include "enhancements.h"
#include "overlay.h"

#include <libultraship/libultraship.h>
#include <ship/window/gui/Gui.h>
#include <ship/window/gui/GuiWindow.h>

#include <algorithm>
#include <cfloat>
#include <cstdio>
#include <memory>

ImFont* Port_Enh_CardFont(); // enhancements.cpp

using PortOverlay::ImageTexture;
using PortOverlay::Rgba;
using PortOverlay::Str;
using PortOverlay::Text;

namespace {

// the window on the stage: from under the menu's header (it ends at y 55) to the hint's line
constexpr float kWinX = 24.0f, kWinY = 60.0f, kWinW = 592.0f, kWinH = 392.0f;
constexpr float kListW = 196.0f;
constexpr float kPortrait = 64.0f, kIcon = 40.0f;
// the detail pane: the trainer's picture and name, then its team, one row each
constexpr float kHeaderH = 72.0f, kRowH = 46.0f, kRowTextX = 46.0f, kRowMovesX = 170.0f;

class MemoryScreenWindow : public Ship::GuiWindow {
  public:
    MemoryScreenWindow() : GuiWindow("gEnhancements.TrainerMemoryOverlay", "Trainer memory") {
    }

    void Draw() override {
        PortEnhMemoryView v;
        if (!Port_Enh_TrainerMemoryEnabled() || !Port_Enh_LatestMemory(&v)) return;
        const ImGuiViewport* vp = ImGui::GetMainViewport();
        const float W = vp->Size.x, H = vp->Size.y;
        if (W <= 0 || H <= 0) return;
        // the picture, then the 4:3 stage the menus are laid out on, in its middle
        const float aspect = Port::AspectSetting() == 1 ? 16.0f / 9.0f : 4.0f / 3.0f;
        const float picW = std::min(W, H * aspect), picH = picW / aspect;
        mScale = picH / 480.0f;
        mX0 = vp->Pos.x + (W - picH * 4.0f / 3.0f) / 2;
        mY0 = vp->Pos.y + (H - picH) / 2;
        mDl = ImGui::GetForegroundDrawList(); // over the game's picture
        mFont = Port_Enh_CardFont();

        if (!v.open) {
            DrawHint(v.hintCLeft != 0);
            return;
        }
        // the frame grows from its middle, then the contents fade in
        const float w = kWinW * v.size, h = kWinH * v.size;
        const float x = kWinX + (kWinW - w) / 2, y = kWinY + (kWinH - h) / 2;
        Rect(x, y, w, h, Rgba(0x08, 0x0C, 0x18, 0xF0), 6.0f);
        Rect(x, y, w, 2.0f, Rgba(0xF8, 0xD8, 0x30, 0xFF), 0.0f);
        if (v.fill <= 0.0f) return;
        mFade = v.fill;
        DrawContents(v);
        mFade = 1.0f;
    }

  protected:
    void DrawElement() override {
    }
    void UpdateElement() override {
    }

  private:
    ImDrawList* mDl = nullptr;
    ImFont* mFont = nullptr;
    float mScale = 1.0f, mX0 = 0.0f, mY0 = 0.0f, mFade = 1.0f;

    ImVec2 P(float x, float y) const {
        return ImVec2(mX0 + x * mScale, mY0 + y * mScale);
    }
    ImU32 Col(int r, int g, int b, int a) const {
        return Rgba(r, g, b, (int)(a * mFade));
    }
    void Rect(float x, float y, float w, float h, ImU32 col, float round) {
        mDl->AddRectFilled(P(x, y), P(x + w, y + h), col, round * mScale);
    }
    // maxw 0: no limit
    void Txt(float x, float y, float size, float maxw, const char* s, ImU32 col) {
        if (maxw <= 0) maxw = 640.0f;
        Text(mDl, mFont, P(x, y).x, P(x, y).y, size * mScale, maxw * mScale, s, col);
    }
    float TextW(float size, const char* s) const {
        return mFont->CalcTextSizeA(size * mScale, FLT_MAX, 0, s).x / mScale;
    }
    void Image(uint32_t key, float x, float y, float size) {
        if (ImTextureID tex = ImageTexture(key)) {
            mDl->AddImageRounded(tex, P(x, y), P(x + size, y + size), ImVec2(0, 0), ImVec2(1, 1),
                                 Col(0xFF, 0xFF, 0xFF, 0xFF), 6.0f * mScale);
        }
    }

    void DrawHint(bool cLeft) {
        const char* hint = cLeft ? Str("PORT_MEMORY_HINT_CLEFT", "Cひだり：トレーナーの きおく", "C-Left: Trainer memory")
                                 : Str("PORT_MEMORY_HINT", "C：トレーナーの きおく", "C: Trainer memory");
        const float w = TextW(14.0f, hint);
        Rect(620.0f - w - 12.0f, 426.0f, w + 12.0f, 22.0f, Rgba(0, 0, 0, 0xA0), 4.0f);
        Txt(620.0f - w - 6.0f, 429.0f, 14.0f, 0, hint, Rgba(0xFF, 0xFF, 0xFF, 0xFF));
    }

    void DrawContents(const PortEnhMemoryView& v) {
        Txt(kWinX + 16.0f, kWinY + 8.0f, 18.0f, 400.0f, Str("PORT_MEMORY_TITLE", "トレーナーの きおく", "Trainer memory"),
            Col(0xFF, 0xFF, 0xFF, 0xFF));
        const char* back = Str("PORT_MEMORY_BACK", "Ｂ：もどる", "B: Back");
        Txt(kWinX + kWinW - 16.0f - TextW(14.0f, back), kWinY + 12.0f, 14.0f, 0, back, Col(0xC0, 0xC0, 0xC0, 0xFF));

        // the trainers (Lv. 50-55 lists all fifteen finalists, so its rows are closer together)
        const bool dense = v.rows > 8;
        const float rowStep = dense ? 22.0f : 42.0f;
        for (int i = 0; i < v.rows && i < PORT_MEM_ROWS; i++) {
            const float ry = kWinY + 36.0f + i * rowStep;
            const int a = v.reached[i] ? 0xFF : 0x90;
            if (i == v.cursor) {
                Rect(kWinX + 8.0f, ry - 3.0f, kListW, rowStep - 4.0f, Col(0x30, 0x50, 0x90, 0xFF), 4.0f);
            }
            char num[8];
            snprintf(num, sizeof num, "%d", i + 1);
            Txt(kWinX + 14.0f, ry, 14.0f, 0, num, Col(0xC0, 0xC0, 0xC0, a));
            Txt(kWinX + 38.0f, ry, 14.0f, kListW - 36.0f,
                v.reached[i] ? v.rowNames[i] : Str("PORT_MEMORY_NOT_MET", "まだ あっていない", "Not met yet"),
                Col(0xFF, 0xFF, 0xFF, a));
        }
        Rect(kWinX + kListW + 16.0f, kWinY + 32.0f, 2.0f, kWinH - 40.0f, Col(0x40, 0x48, 0x60, 0xFF), 0.0f);

        // the highlighted trainer: its picture (once met) and name
        const float x = kWinX + kListW + 32.0f, w = kWinX + kWinW - 12.0f - x;
        const float y = kWinY + 38.0f;
        Rect(x, y, kPortrait, kPortrait, Col(0x20, 0x28, 0x40, 0xC0), 6.0f);
        Image(v.portrait, x, y, kPortrait);
        if (v.cursor >= 0 && v.cursor < PORT_MEM_ROWS && v.reached[v.cursor]) {
            Txt(x + kPortrait + 10.0f, y + 22.0f, 18.0f, w - kPortrait - 10.0f, v.rowNames[v.cursor],
                Col(0xFF, 0xFF, 0xFF, 0xFF));
        }
        const float ty = y + kHeaderH;
        if (v.teamCount == 0) {
            Txt(x, ty, 14.0f, w, Str("PORT_MEMORY_TEAM_UNKNOWN", "てもちは まだ わからない", "Team not seen yet"),
                Col(0xA0, 0xA0, 0xA0, 0xFF));
            return;
        }
        // its team: the icon, name, level and speed, and the moves seen two by two (the others as dashes)
        const float mw = (w - kRowMovesX) / 2;
        for (int i = 0; i < v.teamCount && i < HU_SIDE_MAX; i++) {
            const PortEnhMemoryMon& m = v.team[i];
            const float ry = ty + i * kRowH, tx = x + kRowTextX, mx = x + kRowMovesX;
            Rect(x - 4.0f, ry - 2.0f, w + 8.0f, kRowH - 3.0f, Col(0x20, 0x28, 0x40, 0xC0), 4.0f);
            Image(m.icon, x, ry, kIcon);
            Txt(tx, ry, 14.0f, kRowMovesX - kRowTextX - 6.0f, m.name, Col(0xFF, 0xFF, 0xFF, 0xFF));
            char buf[64];
            if (m.level != 0) {
                snprintf(buf, sizeof buf, "L%u", m.level);
                Txt(tx, ry + 15.0f, 12.0f, 0, buf, Col(0xE0, 0xE0, 0xE0, 0xFF));
            }
            if (m.hasSpeed) {
                const char* label = Str("PORT_MEMORY_SPEED", "すばやさ", "Spe");
                if (m.speed.min == m.speed.max) snprintf(buf, sizeof buf, "%s %u", label, m.speed.min);
                else snprintf(buf, sizeof buf, "%s %u-%u", label, m.speed.min, m.speed.max);
                Txt(tx, ry + 28.0f, 12.0f, kRowMovesX - kRowTextX - 6.0f, buf, Col(0x90, 0xD8, 0xFF, 0xFF));
            }
            for (int k = 0; k < HU_CARD_MOVES; k++) {
                if (m.moves[k][0] == '\0') continue; // an empty slot
                const float kx = mx + (k & 1) * mw, ky = ry + (k >> 1) * 19.0f + 3.0f;
                const bool seen = !(m.moves[k][0] == '-' && m.moves[k][1] == '\0');
                const hu_rgb c = seen ? hu_type_text_color((hu_type)m.moveTypes[k]) : hu_rgb{ 0xFF, 0xFF, 0xFF };
                Txt(kx, ky, 14.0f, mw - 6.0f, m.moves[k], Col(c.r, c.g, c.b, seen ? 0xFF : 0x80));
            }
        }
    }
};

} // namespace

void PortOverlay::InstallMemoryScreen(void* gui) {
    auto w = std::make_shared<MemoryScreenWindow>();
    static_cast<Ship::Gui*>(gui)->AddGuiWindow(w);
    w->Show();
}
