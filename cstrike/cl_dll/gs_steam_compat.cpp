// gs_steam_compat.cpp - see gs_steam_compat.h.
#include "gs_steam_compat.h"

#include <windows.h>
#include <stdio.h>
#include <stdarg.h>

void GS_Log( const char* stage )
{
	FILE* f = fopen( "cstrike\\shadows_cn.log", "a" );
	if ( !f )
		f = fopen( "shadows_cn.log", "a" );
	if ( !f )
		return;
	fprintf( f, "[%lu] %s\n", (unsigned long)GetTickCount(), stage );
	fclose( f );
}

void GS_Logf( const char* fmt, ... )
{
	char buf[512];
	va_list ap;
	va_start( ap, fmt );
	vsnprintf( buf, sizeof( buf ), fmt, ap );
	va_end( ap );
	GS_Log( buf );
}

namespace
{

struct GSLoadLog
{
	GSLoadLog() { GS_Log( "client.dll static init (dll loaded)" ); }
};
GSLoadLog g_gsLoadLog;

typedef ISteamFriends* (__cdecl *SteamFriendsFn)();
typedef ISteamUtils* (__cdecl *SteamUtilsFn)();
typedef bool (__cdecl *SteamAPIInitFn)();

SteamFriendsFn g_pfnSteamFriends = NULL;
SteamUtilsFn g_pfnSteamUtils = NULL;
int g_gsMode = -1; // -1 unknown, 0 real Steam, 1 GSClient

HMODULE SteamModule()
{
	return GetModuleHandleA( "steam_api.dll" );
}

// GSClient's steam_api has no SteamInternal_* exports; its old-style
// friends/utils interfaces have unverified vtable layouts (avatar slots
// 34/35), so on GSClient report no interfaces at all: avatars and the
// friend-block chat check turn off instead of risking a bad vtable call.
bool IsGSClient()
{
	if ( g_gsMode >= 0 )
		return g_gsMode == 1;
	HMODULE steam = SteamModule();
	if ( !steam )
		return false; // not loaded yet; decide later
	g_gsMode = GetProcAddress( steam, "SteamInternal_ContextInit" ) ? 0 : 1;
	GS_Log( g_gsMode ? "steam_api: GSClient mode (avatars off)" : "steam_api: real Steam mode" );
	return g_gsMode == 1;
}

FARPROC FindSteamExport( const char* name )
{
	HMODULE steam = SteamModule();
	if ( !steam )
		return NULL;
	return GetProcAddress( steam, name );
}

} // namespace

ISteamFriends* GS_SteamFriends()
{
	if ( IsGSClient() )
		return NULL;
	if ( !g_pfnSteamFriends )
		g_pfnSteamFriends = (SteamFriendsFn)FindSteamExport( "SteamFriends" );
	return g_pfnSteamFriends ? g_pfnSteamFriends() : NULL;
}

ISteamUtils* GS_SteamUtils()
{
	if ( IsGSClient() )
		return NULL;
	if ( !g_pfnSteamUtils )
		g_pfnSteamUtils = (SteamUtilsFn)FindSteamExport( "SteamUtils" );
	return g_pfnSteamUtils ? g_pfnSteamUtils() : NULL;
}

bool GS_SteamAPI_InitSafe()
{
	SteamAPIInitFn init = (SteamAPIInitFn)FindSteamExport( "SteamAPI_Init" );
	if ( !init )
	{
		GS_Log( "SteamAPI_Init: export missing" );
		return false;
	}
	GS_Log( "SteamAPI_Init: calling" );
	bool ok = false;
	__try
	{
		ok = init();
	}
	__except ( EXCEPTION_EXECUTE_HANDLER )
	{
		GS_Log( "SteamAPI_Init: EXCEPTION caught, continuing without Steam" );
		return false;
	}
	GS_Log( ok ? "SteamAPI_Init: ok" : "SteamAPI_Init: returned false" );
	return ok;
}
