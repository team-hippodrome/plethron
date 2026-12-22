#pragma once
// What the enhancements' ImGui overlays share (summary_bars.cpp, memory_screen.cpp; render thread).
#include <imgui.h>
#include <cstdint>

namespace Port {
int AspectSetting(); // Engine.cpp: 0 = 4:3, 1 = 16:9
} // namespace Port

namespace PortOverlay {
ImU32 Rgba(int r, int g, int b, int a);
// A port string: its translation, else (in the original language) its kana from translations/port_kana.csv, else English.
const char* Str(const char* id, const char* en);
// Text at `size` pixels, squeezed down (to 70%) when it is wider than `maxw`, then clipped.
void Text(ImDrawList* dl, ImFont* f, float x, float y, float size, float maxw, const char* s, ImU32 col);
// A picture the game published (Port_Enh_SetImage), uploaded on first use; nullptr while there is none.
ImTextureID ImageTexture(uint32_t key);
// Adds the trainer memory screen's window to the Gui (Port_Enh_InstallOverlay).
void InstallMemoryScreen(void* gui);
} // namespace PortOverlay
