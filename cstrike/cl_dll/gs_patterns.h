// gs_patterns.h - byte-pattern shapes the GSClient/RAZER steam_api layer
// scans client.dll for (gHUD, JumpSpectator, ScrollTextUp). See
// gs_patterns.cpp. GS_Patterns_Anchor() must be called from a real init path
// so the linker keeps the pattern blocks; it never actually runs them.
#pragma once

void GS_Patterns_Anchor();
