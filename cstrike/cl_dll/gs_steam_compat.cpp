// gs_steam_compat.cpp - see gs_steam_compat.h.
#include "gs_steam_compat.h"

#include <windows.h>

namespace
{

typedef ISteamFriends* (__cdecl *SteamFriendsFn)();
typedef ISteamUtils* (__cdecl *SteamUtilsFn)();

// The accessor function pointers are cached once found; the lookup is retried
// while steam_api.dll is not loaded yet, and the accessor itself is called on
// every use (it may start returning an interface only after login/init).
SteamFriendsFn g_pfnSteamFriends = NULL;
SteamUtilsFn g_pfnSteamUtils = NULL;

FARPROC FindSteamExport( const char* name )
{
	HMODULE steam = GetModuleHandleA( "steam_api.dll" );
	if ( !steam )
		return NULL;
	return GetProcAddress( steam, name );
}

} // namespace

ISteamFriends* GS_SteamFriends()
{
	if ( !g_pfnSteamFriends )
		g_pfnSteamFriends = (SteamFriendsFn)FindSteamExport( "SteamFriends" );
	return g_pfnSteamFriends ? g_pfnSteamFriends() : NULL;
}

ISteamUtils* GS_SteamUtils()
{
	if ( !g_pfnSteamUtils )
		g_pfnSteamUtils = (SteamUtilsFn)FindSteamExport( "SteamUtils" );
	return g_pfnSteamUtils ? g_pfnSteamUtils() : NULL;
}
