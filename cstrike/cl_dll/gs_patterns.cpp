// gs_patterns.cpp - GSClient/RAZER steam_api byte-pattern compatibility.
//
// The GSClient steam_api layer locates things inside the original client.dll
// by scanning for instruction byte patterns. This client does not naturally
// contain three of them (gHUD, JumpSpectator, ScrollTextUp), so the blocks
// below reproduce the exact instruction shapes. They are never executed:
// GS_Patterns_Anchor() references them only under a volatile condition that
// is always false in practice but that the compiler/linker cannot prove
// false, which keeps them alive through /OPT:REF and whole-program
// optimisation. GS_Patterns_Anchor() is called from AdvancedOptions_Init().
//
// Pattern shapes reproduced (wildcards = addresses/immediates):
//   gHUD:          68 <"czero"> B9 <&gHUD> E8 rel32 85 C0
//   JumpSpectator: 8B 44 24 1C 8B 54 24 08 89 81 ** ** ** ** 8B 4C 24 04
//                  8B 44 24 0C 89 0D ** ** ** ** 8B 4C 24 10 89 15 ** ** ** **
//                  8B 54 24 14 A3 ** ** ** ** 8B 44 24 18 68 ** ** ** **
//                  89 0D ** ** ** ** 89 15 ** ** ** ** A3 ** ** ** **
//                  FF 15 ** ** ** ** 83 C4 04 C7 ...
//   ScrollTextUp a: 66 ** ** ** ** ** ** 55 56 57 74 ** E8 ** ** ** ** 8B 10
//                  8D ** ** ** 68 00 02 00 00 51 68 ...
//   ScrollTextUp b: FF 15 ** ** ** ** 83 C4 ** 66 ** ** ** ** ** ** 89 ...
//
// Note on the A3 (mov moffs32, eax) instructions: MASM encodes
// "mov dword ptr [absolute], eax" with the accumulator moffs form. Verify
// with dumpbin /disasm on the first cloud build; if a future assembler emits
// 89 05 instead, the JumpSpectator pattern will not match.
//
// gHUD resolution detail (reverse-engineered from GSClient steam_api.dll,
// resolver 0x1d25380 -> scan 0x1d258e0): it first searches the whole module
// image for the FIRST occurrence of the string "czero" and uses that
// address as an anchor; it then scans for a dword equal to the anchor
// immediately followed by the pattern B9 <&gHUD> E8 rel32 85 C0, and reads
// gHUD from the B9 operand. So the push in GS_Pattern_GHud must reference
// whichever "czero" comes first in the image. cn-build-4 failed because
// the pooled "czero" literal in .rdata (from gHUD.IsGame("czero") call
// sites) preceded our private copy in .data, so the anchor never matched
// our block. Two countermeasures below:
//  1. Our copy lives in a .text subsection, ahead of .rdata, making it
//     the first "czero" in the image and therefore the anchor.
//  2. GS_Pattern_GHudCall() is a plain C++ gHUD.IsGame("czero") call,
//     which references the pooled literal; if the compiler emits the
//     push/mov ecx/call/test shape, that site matches the pooled anchor
//     even if (1) does not hold.
#include "hud.h"
#include "gs_patterns.h"

#pragma section( ".text$gs", read, execute )
extern "C" __declspec( allocate( ".text$gs" ) ) const char g_gsPatternCzero[] = "czero";

extern "C"
{
int g_gsPatternA = 0;
int g_gsPatternB = 0;
int g_gsPatternC = 0;
int g_gsPatternD = 0;
int g_gsPatternE = 0;
int g_gsPatternF = 0;
int g_gsPatternFlag = 0;
short g_gsPatternWord = 0;
short g_gsPatternWord2 = 0;
void* GS_Pattern_ReturnPtr();
// Valid call target in case GSClient ever executes a pattern block
// through a hook trampoline; calling through NULL would crash.
void (__cdecl *g_gsPatternFnPtr)() = (void (__cdecl *)())GS_Pattern_ReturnPtr;
volatile int g_gsPatternGate = 0;

void* GS_Pattern_ReturnPtr()
{
	return &g_gsPatternA;
}

} // extern "C"

// Note: the gHUD block calls GS_Pattern_ReturnPtr (any rel32 call target
// matches the wildcard); a __thiscall free-function thunk is ill-formed
// (C3865), and the block is never executed anyway.

#pragma optimize( "", off )

extern "C" __declspec(naked) void GS_Pattern_GHud()
{
	__asm
	{
		push offset g_gsPatternCzero	// 68 imm32  ("czero")
		mov ecx, offset gHUD			// B9 imm32  (&gHUD)
		call GS_Pattern_ReturnPtr		// E8 rel32
		test eax, eax					// 85 C0
		ret
	}
}

extern "C" __declspec(naked) void __stdcall GS_Pattern_JumpSpectator( int, int, int, int, int, int, int )
{
	__asm
	{
		mov eax, dword ptr [esp+1Ch]		// 8B 44 24 1C
		mov edx, dword ptr [esp+8]			// 8B 54 24 08
		mov dword ptr [ecx+1F8h], eax		// 89 81 F8 01 00 00
		mov ecx, dword ptr [esp+4]			// 8B 4C 24 04
		mov eax, dword ptr [esp+0Ch]		// 8B 44 24 0C
		mov dword ptr [g_gsPatternA], ecx	// 89 0D addr
		mov ecx, dword ptr [esp+10h]		// 8B 4C 24 10
		mov dword ptr [g_gsPatternB], edx	// 89 15 addr
		mov edx, dword ptr [esp+14h]		// 8B 54 24 14
		mov dword ptr [g_gsPatternC], eax	// A3 addr
		mov eax, dword ptr [esp+18h]		// 8B 44 24 18
		push offset g_gsPatternCzero		// 68 addr
		mov dword ptr [g_gsPatternD], ecx	// 89 0D addr
		mov dword ptr [g_gsPatternE], edx	// 89 15 addr
		mov dword ptr [g_gsPatternF], eax	// A3 addr
		call dword ptr [g_gsPatternFnPtr]	// FF 15 addr
		add esp, 4							// 83 C4 04
		mov dword ptr [g_gsPatternFlag], 1	// C7 05 addr 01 00 00 00
		ret 1Ch								// C2 1C 00
	}
}

extern "C" __declspec(naked) void GS_Pattern_ScrollTextUpA()
{
	__asm
	{
		cmp word ptr [g_gsPatternWord], bx	// 66 39 1D addr
		push ebp							// 55
		push esi							// 56
		push edi							// 57
		je gs_scroll_a_done					// 74 rel8
		call GS_Pattern_ReturnPtr			// E8 rel32
		mov edx, dword ptr [eax]			// 8B 10
		lea eax, dword ptr [esp+10h]		// 8D 44 24 10
		push 200h							// 68 00 02 00 00
		push ecx							// 51
		push offset g_gsPatternCzero		// 68 addr
		add esp, 0Ch
	gs_scroll_a_done:
		pop edi
		pop esi
		pop ebp
		ret
	}
}

extern "C" __declspec(naked) void GS_Pattern_ScrollTextUpB()
{
	__asm
	{
		call dword ptr [g_gsPatternFnPtr]		// FF 15 addr
		add esp, 4								// 83 C4 04
		mov word ptr [g_gsPatternWord2], bx		// 66 89 1D addr
		mov dword ptr [g_gsPatternA], ebx		// 89 1D addr
		ret
	}
}

// Plain C++ shape referencing the pooled "czero" literal (see header note).
// Never called in practice; kept alive by the anchor gate below.
__declspec( noinline ) int GS_Pattern_GHudCall()
{
	if ( gHUD.IsGame( "czero" ) )
		return 1;
	return 0;
}

#pragma optimize( "", on )

extern "C"
{

void GS_Pattern_GHud();
void __stdcall GS_Pattern_JumpSpectator( int, int, int, int, int, int, int );
void GS_Pattern_ScrollTextUpA();
void GS_Pattern_ScrollTextUpB();

} // extern "C"

// Referenced from AdvancedOptions_Init(). The gate is volatile and never set
// to the magic value, so the pattern blocks are kept but never run.
void GS_Patterns_Anchor()
{
	if ( g_gsPatternGate == 0x47535054 )	// 'GSPT', never true
	{
		GS_Pattern_GHudCall();
		GS_Pattern_GHud();
		GS_Pattern_JumpSpectator( 0, 0, 0, 0, 0, 0, 0 );
		GS_Pattern_ScrollTextUpA();
		GS_Pattern_ScrollTextUpB();
	}
}
