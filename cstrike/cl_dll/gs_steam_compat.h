// gs_steam_compat.h - GSClient/RAZER steam_api compatibility.
//
// The steamworks headers in external/steamworks define the inline accessors
// SteamFriends()/SteamUtils() on top of SteamInternal_ContextInit /
// SteamInternal_FindOrCreateUserInterface. The GSClient steam_api.dll used by
// RAZER-style protocol-49 builds does not export those two functions, so a
// client.dll referencing them fails to load there at all. It does export the
// old-style accessors SteamFriends/SteamUtils (plus SteamAPI_Init /
// SteamAPI_GetHSteamUser), so resolve those dynamically instead and never
// reference SteamInternal_*.
//
// Version risk (unverified on a real GSClient install): the headers here are
// SteamFriends017 / SteamUtils010, while the old accessor returns whatever
// older interface version GSClient emulates. The methods actually called are
// GetFriendRelationship (vtable slot 5), GetSmallFriendAvatar (slot 34),
// GetMediumFriendAvatar (slot 35), GetImageSize (slot 5) and GetImageRGBA
// (slot 6) in the 017/010 layouts. The slot-5/6 methods sit at the head of
// their interfaces and have been there since the earliest versions, so they
// are expected to line up; the avatar slots assume GSClient's friends vtable
// has the same entries before them as SteamFriends017. If avatars crash or
// show garbage on GSClient, make GS_SteamFriends() return NULL (avatars and
// the friend-block chat check then simply turn off).
#pragma once

#include "isteamfriends.h"
#include "isteamutils.h"

// NULL when steam_api.dll or the old-style accessor is absent (or the
// accessor itself returns NULL, e.g. not logged in). Callers already
// null-check, exactly as they did with SteamFriends()/SteamUtils().
ISteamFriends* GS_SteamFriends();
ISteamUtils* GS_SteamUtils();

// Startup checkpoint log (cstrike\\shadows_cn.log), flushed per line so a
// silent crash still leaves the last stage reached.
void GS_Log( const char* stage );
void GS_Logf( const char* fmt, ... );
// SteamAPI_Init resolved dynamically and SEH-guarded: on GSClient it is
// untested territory and must never take the client down.
bool GS_SteamAPI_InitSafe();
