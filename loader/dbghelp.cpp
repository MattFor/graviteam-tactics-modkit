// A stand-in dbghelp.dll. The game's first library imports it, so it runs before the game starts a thread.
// Wine deadlocks when two threads use the desktop for the first time while one of them loads a library, and the game
// does that at each start: it stops there about every second time. Here the main thread makes the desktop while it is alone.
// The other thread also makes and frees Vulkan instances. With the last one the NVIDIA driver is unloaded and closes its
// display, which can deadlock with the main thread's first icon. Here the process keeps an instance, so the driver stays.
#include <windows.h>

#include <cstring>

// clang-format off
#define EXPORTS \
	X(_EFN_DumpImage) X(block) X(chksym) X(dbghelp) X(DbgHelpCreateUserDump) X(DbgHelpCreateUserDumpW) X(dh) X(EnumDirTree) X(EnumDirTreeW) \
	X(EnumerateLoadedModules) X(EnumerateLoadedModules64) X(EnumerateLoadedModulesEx) X(EnumerateLoadedModulesExW) X(EnumerateLoadedModulesW64) \
	X(ExtensionApiVersion) X(FindDebugInfoFile) X(FindDebugInfoFileEx) X(FindDebugInfoFileExW) X(FindExecutableImage) X(FindExecutableImageEx) \
	X(FindExecutableImageExW) X(FindFileInPath) X(FindFileInSearchPath) X(fptr) X(GetSymLoadError) X(GetTimestampForLoadedLibrary) X(homedir) \
	X(ImageDirectoryEntryToData) X(ImageDirectoryEntryToDataEx) X(ImagehlpApiVersion) X(ImagehlpApiVersionEx) X(ImageNtHeader) X(ImageRvaToSection) \
	X(ImageRvaToVa) X(inlinedbg) X(itoldyouso) X(lmi) X(lminfo) X(lmsourcesinfo) X(MakeSureDirectoryPathExists) X(MiniDumpReadDumpStream) \
	X(MiniDumpWriteDump) X(omap) X(optdbgdump) X(optdbgdumpaddr) X(RangeMapAddPeImageSections) X(RangeMapCreate) X(RangeMapFree) X(RangeMapRead) \
	X(RangeMapRemove) X(RangeMapWrite) X(RemoveInvalidModuleList) X(ReportSymbolLoadSummary) X(SearchTreeForFile) X(SearchTreeForFileW) \
	X(SetCheckUserInterruptShared) X(SetSymLoadError) X(srcfiles) X(stack_force_ebp) X(stackdbg) X(StackWalk) X(StackWalk2) X(StackWalk64) X(StackWalkEx) \
	X(sym) X(SymAddrIncludeInlineTrace) X(SymAddSourceStream) X(SymAddSourceStreamA) X(SymAddSourceStreamW) X(SymAddSymbol) X(SymAddSymbolW) \
	X(SymAllocDiaString) X(SymCleanup) X(SymCompareInlineTrace) X(SymDeleteSymbol) X(SymDeleteSymbolW) X(SymEnumerateModules) X(SymEnumerateModules64) \
	X(SymEnumerateModulesW64) X(SymEnumerateSymbols) X(SymEnumerateSymbols64) X(SymEnumerateSymbolsW) X(SymEnumerateSymbolsW64) X(SymEnumLines) \
	X(SymEnumLinesW) X(SymEnumProcesses) X(SymEnumSourceFiles) X(SymEnumSourceFilesW) X(SymEnumSourceFileTokens) X(SymEnumSourceLines) \
	X(SymEnumSourceLinesW) X(SymEnumSym) X(SymEnumSymbols) X(SymEnumSymbolsEx) X(SymEnumSymbolsExW) X(SymEnumSymbolsForAddr) X(SymEnumSymbolsForAddrW) \
	X(SymEnumSymbolsW) X(SymEnumTypes) X(SymEnumTypesByName) X(SymEnumTypesByNameW) X(SymEnumTypesW) X(SymFindDebugInfoFile) X(SymFindDebugInfoFileW) \
	X(SymFindExecutableImage) X(SymFindExecutableImageW) X(SymFindFileInPath) X(SymFindFileInPathW) X(SymFreeDiaString) X(SymFromAddr) X(SymFromAddrW) \
	X(SymFromIndex) X(SymFromIndexW) X(SymFromInlineContext) X(SymFromInlineContextW) X(SymFromName) X(SymFromNameW) X(SymFromToken) X(SymFromTokenW) \
	X(SymFunctionTableAccess) X(SymFunctionTableAccess64) X(SymFunctionTableAccess64AccessRoutines) X(SymGetDiaSession) X(SymGetDiaSource) \
	X(SymGetExtendedOption) X(SymGetFileLineOffsets64) X(SymGetHomeDirectory) X(SymGetHomeDirectoryW) X(SymGetLineFromAddr) X(SymGetLineFromAddr64) \
	X(SymGetLineFromAddrEx) X(SymGetLineFromAddrW) X(SymGetLineFromAddrW64) X(SymGetLineFromInlineContext) X(SymGetLineFromInlineContextW) \
	X(SymGetLineFromName) X(SymGetLineFromName64) X(SymGetLineFromNameEx) X(SymGetLineFromNameW64) X(SymGetLineNext) X(SymGetLineNext64) \
	X(SymGetLineNextEx) X(SymGetLineNextW64) X(SymGetLinePrev) X(SymGetLinePrev64) X(SymGetLinePrevEx) X(SymGetLinePrevW64) X(SymGetModuleBase) \
	X(SymGetModuleBase64) X(SymGetModuleInfo) X(SymGetModuleInfo64) X(SymGetModuleInfoW) X(SymGetModuleInfoW64) X(SymGetOmapBlockBase) X(SymGetOmaps) \
	X(SymGetOptions) X(SymGetParentWindow) X(SymGetScope) X(SymGetScopeW) X(SymGetSearchPath) X(SymGetSearchPathW) X(SymGetSourceFile) \
	X(SymGetSourceFileChecksum) X(SymGetSourceFileChecksumW) X(SymGetSourceFileFromToken) X(SymGetSourceFileFromTokenByTokenName) \
	X(SymGetSourceFileFromTokenByTokenNameW) X(SymGetSourceFileFromTokenW) X(SymGetSourceFileToken) X(SymGetSourceFileTokenByTokenName) \
	X(SymGetSourceFileTokenByTokenNameW) X(SymGetSourceFileTokenW) X(SymGetSourceFileW) X(SymGetSourceVarFromToken) X(SymGetSourceVarFromTokenW) \
	X(SymGetSymbolFile) X(SymGetSymbolFileW) X(SymGetSymFromAddr) X(SymGetSymFromAddr64) X(SymGetSymFromName) X(SymGetSymFromName64) X(SymGetSymNext) \
	X(SymGetSymNext64) X(SymGetSymPrev) X(SymGetSymPrev64) X(SymGetTypeFromName) X(SymGetTypeFromNameW) X(SymGetTypeInfo) X(SymGetTypeInfoEx) \
	X(SymGetUnwindInfo) X(SymInitialize) X(SymInitializeW) X(SymLoadModule) X(SymLoadModule64) X(SymLoadModuleEx) X(SymLoadModuleExW) X(SymMatchFileName) \
	X(SymMatchFileNameW) X(SymMatchString) X(SymMatchStringA) X(SymMatchStringW) X(SymNext) X(SymNextW) X(SymPrev) X(SymPrevW) X(SymQueryInlineTrace) \
	X(SymRefreshModuleList) X(SymRegisterCallback) X(SymRegisterCallback64) X(SymRegisterCallbackW64) X(SymRegisterFunctionEntryCallback) \
	X(SymRegisterFunctionEntryCallback64) X(SymRegisterGetSourcePathPartCallback) X(SymRegisterSourceFileUrlListCallback) X(SymSearch) X(SymSearchW) \
	X(SymSetContext) X(SymSetDiaSession) X(SymSetExtendedOption) X(SymSetHomeDirectory) X(SymSetHomeDirectoryW) X(SymSetOptions) X(SymSetParentWindow) \
	X(SymSetScopeFromAddr) X(SymSetScopeFromIndex) X(SymSetScopeFromInlineContext) X(SymSetSearchPath) X(SymSetSearchPathW) X(SymSetServiceManager) \
	X(SymSetSymWithAddr64) X(SymSrvDeltaName) X(SymSrvDeltaNameW) X(SymSrvGetFileIndexes) X(SymSrvGetFileIndexesW) X(SymSrvGetFileIndexInfo) \
	X(SymSrvGetFileIndexInfoW) X(SymSrvGetFileIndexString) X(SymSrvGetFileIndexStringW) X(SymSrvGetSupplement) X(SymSrvGetSupplementW) X(SymSrvIsStore) \
	X(SymSrvIsStoreW) X(SymSrvStoreFile) X(SymSrvStoreFileW) X(SymSrvStoreSupplement) X(SymSrvStoreSupplementW) X(SymUnDName) X(SymUnDName64) \
	X(SymUnloadModule) X(SymUnloadModule64) X(UnDecorateSymbolName) X(UnDecorateSymbolNameW) X(vc7fpo) X(WinDbgExtensionDllInit)
// clang-format on

namespace
{
	enum
	{
#define X( name ) id_##name,
		EXPORTS
#undef X
				count
	};

	const char* const names[] = {
#define X( name ) #name,
		EXPORTS
#undef X
	};

	void hold_vulkan()
	{
		struct
		{
			int         type    = 1; // VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, the rest is optional
			const void* rest[7] = {};
		} info;
		void*   instance;
		HMODULE vulkan = LoadLibraryA( "vulkan-1.dll" );
		if ( auto create = vulkan ? ( int( WINAPI* )( const void*, const void*, void** ) )( void* )GetProcAddress( vulkan, "vkCreateInstance" ) : nullptr )
		{
			create( &info, nullptr, &instance );
		}
	}

	uintptr_t missing()
	{
		SetLastError( ERROR_PROC_NOT_FOUND );
		return 0;
	}
} // namespace

extern "C" void* passed_on[count];
void*            passed_on[count];

// Each export jumps to the system's function of that name.
#define X( name )                                                                \
	extern "C" __declspec( dllexport ) __attribute__( ( naked ) ) void name()    \
	{                                                                            \
		asm( "jmp *%c0+passed_on(%%rip)" ::"i"( id_##name * sizeof( void* ) ) ); \
	}
EXPORTS
#undef X

BOOL WINAPI DllMain( HINSTANCE instance, DWORD reason, void* )
{
	if ( reason == DLL_PROCESS_ATTACH )
	{
		DisableThreadLibraryCalls( instance );
		GetDesktopWindow();
		if ( GetProcAddress( GetModuleHandleA( "ntdll.dll" ), "wine_get_version" ) )
		{
			hold_vulkan();
		}
		char path[MAX_PATH];
		GetSystemDirectoryA( path, sizeof path - 16 );
		strcat( path, "\\dbghelp.dll" );
		HMODULE system = LoadLibraryA( path );
		for ( int i = 0; i < count; ++i )
		{
			void* target = system ? ( void* )GetProcAddress( system, names[i] ) : nullptr;
			passed_on[i] = target ? target : ( void* )missing;
		}
	}
	return TRUE;
}
