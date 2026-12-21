#include <3ds.h>
#include "memory.h"
#include "sysplugin_menu.h"

#ifdef __INTELLISENSE__
#define __attribute__(x)
#endif

#define PLUGIN_CODE(id)   __attribute__((section(".plugin_" #id), used))
#define PLUGIN_RODATA(id) __attribute__((section(".pluginrodata_" #id), used))
#define PLUGIN_DATA(id)   __attribute__((section(".plugindata_" #id), used))
#define PLUGIN_BSS(id)    __attribute__((section(".pluginbss_" #id), used))

#define NOP 0xE1A00000u

extern void *pluginTable_coin[];
#define COIN_MENU__MapPage ((bool(*)(Handle,u32,u32*,u32*))pluginTable_coin[12])
#define COIN_MENU__UnmapPage ((void(*)(u32))pluginTable_coin[13])
#define COIN_MENU__TempAlloc ((bool(*)(u32,u32*))pluginTable_coin[14])
#define COIN_MENU__TempFree ((void(*)(u32,u32))pluginTable_coin[15])
#define COIN_MENU__BridgeSend ((bool(*)(u32,u32,const void*,u32))pluginTable_coin[16])
#define COIN_HOST__FSUSER_OpenArchive       ((Result(*)(FS_Archive*,FS_ArchiveID,FS_Path))pluginTable_coin[0])
#define COIN_HOST__FSUSER_CloseArchive      ((Result(*)(FS_Archive))pluginTable_coin[1])
#define COIN_HOST__FSUSER_OpenFile          ((Result(*)(Handle*,FS_Archive,FS_Path,u32,u32))pluginTable_coin[2])
#define COIN_HOST__FSFILE_Read              ((Result(*)(Handle,u32*,u64,void*,u32))pluginTable_coin[3])
#define COIN_HOST__FSFILE_Close             ((Result(*)(Handle))pluginTable_coin[4])
#define COIN_HOST__fsMakePath               ((FS_Path(*)(FS_PathType,const void*))pluginTable_coin[5])

#define COIN_NEWSLIST_ICON_SIZE 0x1200u
#define COIN_HOME_ICON_RLE_BYTES 1516u
#define COIN_NEWSLIST_ICON_PACK_SIZE (4u * COIN_NEWSLIST_ICON_SIZE)
#define COIN_ASSET_VERSION_MAGIC 0x56584E33u
#define COIN_NEWSLIST_ICON_ALLOC_SIZE 0x5000u
#define COIN_NEWSLIST_ICON_PAGES 5u

#define COIN_HOST__svcGetProcessId ((Result(*)(u32*,Handle))pluginTable_coin[17])

#define COIN_HOME_WORDS 74u
#define COIN_HOME_BOOT_EPOCH 54u
#define COIN_HOME_SEALED 55u
#define COIN_HOME_READY 57u
#define COIN_HOME_ACTIVE_DAT 58u
#define COIN_HOME_ACTIVE_BIN 59u
#define COIN_HOME_ACTIVE_CHANGE 60u
#define COIN_HOME_PID 61u
#define COIN_HOME_NATIVE_BUSY 62u

PLUGIN_BSS(coin) static u64 g_coinHomeTitle;
PLUGIN_BSS(coin) static u16 g_coinHomeVersion;
PLUGIN_BSS(coin) static u32 g_coinHomeTextSize;
PLUGIN_BSS(coin) static u32 g_coinHomeRw;
PLUGIN_BSS(coin) static u32 g_coinHomeRwPages;
PLUGIN_BSS(coin) static u32 g_coinAllocated;
#define V4_REQ 64u
#define V4_GRANT 65u
#define V4_QUARANTINED 66u
#define V4_DELEGATED 67u
#define V4_ABI 72u
#define V4_MAGIC 0x34564F43u
PLUGIN_BSS(coin) static volatile u32 *g_coinLifecycleControl;
// preparing HOME doesn't mean it actually started
enum { HOME_IDLE, HOME_OBSERVE, HOME_PATCHED, HOME_UNTRACKED, HOME_INTERRUPTED, HOME_STOCK };
PLUGIN_BSS(coin) static u8 g_coinHomeLaunch;
PLUGIN_BSS(coin) static u64 g_coinLaunchTitle;
PLUGIN_BSS(coin) static bool g_coinHomeNewsPatched;

extern void PLUGIN_coin_ClearTransientHomePointer(void);
extern bool PLUGIN_coin_InitializeHomeMenuState(u16 *coinDat, u32 *coinData, u16 *coinChange, u32 homePointer, u32 *accounting);
extern bool PLUGIN_coin_AchievementsEnabledForLoader(void);

extern u16 PLUGIN_coin_dat;
extern u32 PLUGIN_coin_bin[4];
extern u16 PLUGIN_coin_change[4];
extern u32 PLUGIN_coin_homePtr, PLUGIN_coin_gateControl, PLUGIN_coin_gateHomePtr;
extern const u8 PLUGIN_coin_pageAccountingEnd[], PLUGIN_coin_pageGate[], PLUGIN_coin_pageGateEnd[];
extern u32 PLUGIN_coin_catchupArgs[2];
extern u32 PLUGIN_coin_prepareCatchupAlias, PLUGIN_coin_retryCatchupAlias;
extern u32 PLUGIN_coin_applyCatchupAlias, PLUGIN_coin_finishCatchupAlias;
extern void PLUGIN_coin_catchupClosureStart(void), PLUGIN_coin_catchupClosureEnd(void);
typedef struct CoinCatchupArgs CoinCatchupArgs;
extern void PLUGIN_coin_PrepareHomeCatchup(const u8 *, u32, u32, const CoinCatchupArgs *);
extern void PLUGIN_coin_RetryHomeCatchup(const CoinCatchupArgs *);
extern void PLUGIN_coin_ApplyHomeCatchup(u8 *, u32 *, u16 *, u16 *, volatile u32 *);
extern void PLUGIN_coin_FinishHomeCatchupSave(u8 *, Result, volatile u32 *);
extern u32 PLUGIN_coin_homeNewsIconSource;
extern const u8 PLUGIN_coin_homeNewsIcon[], PLUGIN_coin_homeNewsIconEnd[];
extern const u8 PLUGIN_coin_homeNewsResolverStart[];
extern const u8 PLUGIN_coin_newsListResolverStart[], PLUGIN_coin_newsListResolverEnd[];
extern u32 PLUGIN_coin_newslistCopyAliasWord;
extern u32 PLUGIN_coin_homePtmHistoryFunction;
extern u32 PLUGIN_coin_handoffControl;
extern void PLUGIN_coin_bootEnter(void), PLUGIN_coin_bootEnd(void), PLUGIN_coin_bootReady(void);
extern u32 PLUGIN_coin_bootInit, PLUGIN_coin_bootUnlock, PLUGIN_coin_bootCalc, PLUGIN_coin_bootPresent;
extern void PLUGIN_coin_legacyEnter(void), PLUGIN_coin_legacyEnd(void), PLUGIN_coin_legacyNoUnlock(void);
extern u32 PLUGIN_coin_legacyWords[8];
extern u32 PLUGIN_coin_accountingLoadTarget;
extern u32 PLUGIN_coin_accountingLoadPrologue2;
extern u32 PLUGIN_coin_accountingSaveTarget;
extern u32 PLUGIN_coin_accountingWriteReturn;
extern void PLUGIN_coin_accountingWriteHook(void);
extern u32 PLUGIN_coin_settingsSaveTarget;
extern u32 PLUGIN_coin_settingsSaveReturn;
extern void PLUGIN_coin_settingsSaveHook(void);
extern void PLUGIN_coin_accountingLoadHook(void);
extern void PLUGIN_coin_accountingSaveHook(void);
extern u32 PLUGIN_coin_homeUIReturn;
extern void PLUGIN_coin_homeLoaderPatch(void);
extern void PLUGIN_coin_homeLoaderUIHook(void);
extern void PLUGIN_coin_preCoinHook(void);
extern void PLUGIN_coin_rtcDayGateHook(void);
extern void PLUGIN_coin_historyDiagHook(void);
extern void PLUGIN_coin_costPlus3Hook(void);
extern void PLUGIN_coin_NewslistIconHook(void);
extern u32 PLUGIN_coin_newslistIconBaseWord;
extern u32 PLUGIN_coin_newslistIconOriginalWord;
extern u32 PLUGIN_coin_newslistIconResumeWord;
extern void PLUGIN_coin_HomeNewsIconHook(void);
extern u32 PLUGIN_coin_homeNewsIconOriginalWord;
extern u32 PLUGIN_coin_homeNewsIconResumeWord;

PLUGIN_DATA(coin) static u32 g_coinNewslistIconBase;

extern u32 PLUGIN_coin_svcConvertVAToPA(const void *va, bool writeCheck);
extern void PLUGIN_coin_svcFlushEntireDataCache(void);
extern void PLUGIN_coin_svcInvalidateEntireInstructionCache(void);

__asm__(
    ".section .plugin_coin.news,\"ax\",%progbits\n"
    ".balign 4\n"
    ".balign 0x40\n"
    ".global PLUGIN_coin_homeNewsResolverStart\n"
    "PLUGIN_coin_homeNewsResolverStart:\n"
    ".global PLUGIN_coin_homeNewsIconSource\n"
    "PLUGIN_coin_homeNewsIconSource:\n"
    ".word 0\n"
    "PLUGIN_coin_homeNewsIconBytes:\n"
    ".word PLUGIN_coin_homeNewsIconEnd - PLUGIN_coin_homeNewsIcon\n"
    ".global PLUGIN_coin_homeNewsIconOriginalWord\n"
    "PLUGIN_coin_homeNewsIconOriginalWord:\n"
    ".word 0\n"
    ".global PLUGIN_coin_homeNewsIconResumeWord\n"
    "PLUGIN_coin_homeNewsIconResumeWord:\n"
    ".word 0\n"
    "PLUGIN_coin_homeNewsCoinLowWord:\n"
    ".word 0x6E696F63\n"
    "PLUGIN_coin_homeNewsCoinHighBaseWord:\n"
    ".word 0x00040030\n"

    // replay Nintendo HOME code, MatchHomeNewsIconCall checks it
    ".global PLUGIN_coin_HomeNewsIconHook\n"
    ".type PLUGIN_coin_HomeNewsIconHook, %function\n"
    "PLUGIN_coin_HomeNewsIconHook:\n"
    // HOME Menu uses the same notification icon ABI as the NewsList applet
    "push {r0-r3}\n"
    "ldr r12, [r1]\n"
    "adr lr, PLUGIN_coin_homeNewsCoinLowWord\n"
    "ldr lr, [lr]\n"
    "cmp r12, lr\n"
    "bne 2f\n"
    "ldr r12, [r1, #4]\n"
    "adr lr, PLUGIN_coin_homeNewsCoinHighBaseWord\n"
    "ldr lr, [lr]\n"
    "subs r12, r12, lr\n"
    "cmp r12, #3\n"
    "bhi 2f\n"
    "ldr r2, [sp, #16]\n"
    "cmp r2, #0x1200\n"
    "blo 2f\n"
    "mov r2, r3\n"
    "ldr r0, PLUGIN_coin_homeNewsIconSource\n"
    "ldr r1, PLUGIN_coin_homeNewsIconBytes\n"
    "bl PLUGIN_coin_DecodeHomeIcon\n"
    "cmp r0, #0\n"
    "beq 2f\n"
    "ldr r1, [sp, #20]\n"
    "cmp r1, #0\n"
    "strne r0, [r1]\n"
    "add sp, sp, #16\n"
    "b 3f\n"
    "2:\n"
    // non-coin stuff stays on Nintendo's resolver
    "pop {r0-r3}\n"
    "adr r12, PLUGIN_coin_homeNewsIconOriginalWord\n"
    "ldr r12, [r12]\n"
    "blx r12\n"
    "3:\n"
    // replay Nintendo HOME Menu's MOV, then go back after its BL/MOV
    "mov r0, #0x40\n"
    "adr r12, PLUGIN_coin_homeNewsIconResumeWord\n"
    "ldr pc, [r12]\n"

    ".balign 4\n"
    ".section .pluginrodata_coin,\"a\",%progbits\n"
    ".balign 4\n"
    ".global PLUGIN_coin_homeNewsIcon\n"
    "PLUGIN_coin_homeNewsIcon:\n"
    // count and colour for each run in the 48x48 icon
    ".include \"../../../coin_home_icon.inc\"\n"
    ".global PLUGIN_coin_homeNewsIconEnd\n"
    "PLUGIN_coin_homeNewsIconEnd:\n"
);

// check the whole icon first so stock never gets a half-drawn one
__attribute__((section(".plugin_coin.news"),used,no_reorder,optimize("Os"))) static u32 PLUGIN_coin_DecodeHomeIcon(
    const u16 *runs, u32 bytes, u16 *destination)
{
    if (bytes != COIN_HOME_ICON_RLE_BYTES)
        return 0;
    u32 left = COIN_NEWSLIST_ICON_SIZE / sizeof(u16);
    const u16 *end = runs + bytes / sizeof(u16);
    for (const u16 *p = runs; p != end; p += 2)
    {
        if ((u32)p[0] - 1u >= left)
            return 0;
        left -= p[0];
    }
    if (left)
        return 0;
    for (; runs != end; runs += 2)
    {
        u16 colour = runs[1];
        u32 count = runs[0];
        do *destination++ = colour; while (--count);
    }
    return COIN_NEWSLIST_ICON_SIZE;
}

__attribute__((section(".plugin_coin.news"),used,no_reorder)) static void PLUGIN_coin_homeNewsResolverEnd(void) {}

// runs from NewsList's kernel alias, so no Loader globals or host calls here
__attribute__((section(".plugin_coin.news"),used)) __attribute__((no_reorder,aligned(0x40))) static void PLUGIN_coin_CopyNewslistIcon(
    const u32 *processId,
    u32 *destination,
    u32 capacity,
    u32 *outSize,
    const u32 *icons
)
{
    if (processId[0] != 0x6E696F63u) // "coin"
        return;

    u32 difficulty = processId[1] - 0x00040030u;
    if (difficulty >= 4u || !icons || capacity < COIN_NEWSLIST_ICON_SIZE)
        return;

    const u32 *icon = icons + difficulty * (COIN_NEWSLIST_ICON_SIZE / sizeof(u32));
    for (u32 i = 0; i < COIN_NEWSLIST_ICON_SIZE / sizeof(u32); i++)
        destination[i] = icon[i];

    if (outSize)
        *outSize = COIN_NEWSLIST_ICON_SIZE;
}

__attribute__((section(".plugin_coin.news"),used)) __attribute__((no_reorder)) void PLUGIN_coin_copyNewslistEnd(void) {}

__asm__(
    ".section .plugin_coin.news,\"ax\",%progbits\n"
    ".balign 4\n"
    // runs through the NewsList applet's K11 alias, dont touch Loader VA data here
    ".balign 0x40\n"
    ".global PLUGIN_coin_newsListResolverStart\n"
    "PLUGIN_coin_newsListResolverStart:\n"
    ".global PLUGIN_coin_newslistCopyAliasWord\n"
    "PLUGIN_coin_newslistCopyAliasWord:\n"
    ".word 0\n"
    ".global PLUGIN_coin_newslistIconBaseWord\n"
    "PLUGIN_coin_newslistIconBaseWord:\n"
    ".word 0\n"
    ".global PLUGIN_coin_newslistIconOriginalWord\n"
    "PLUGIN_coin_newslistIconOriginalWord:\n"
    ".word 0\n"
    ".global PLUGIN_coin_newslistIconResumeWord\n"
    "PLUGIN_coin_newslistIconResumeWord:\n"
    ".word 0\n"

    // same for Nintendo NewsList, MatchNewslistIconCall checks the call
    ".global PLUGIN_coin_NewslistIconHook\n"
    ".type PLUGIN_coin_NewslistIconHook, %function\n"
    "PLUGIN_coin_NewslistIconHook:\n"
    // keep Nintendo's stack args intact
    "push {r4-r9}\n"
    "ldr r6, [sp, #24]\n"      // capacity
    "ldr r7, [sp, #28]\n"      // outSize
    "mov r4, r1\n"             // processId
    "mov r5, r3\n"             // destination
    "sub sp, sp, #8\n"
    "str r6, [sp]\n"
    "str r7, [sp, #4]\n"
    "adr r12, PLUGIN_coin_newslistIconOriginalWord\n"
    "ldr r12, [r12]\n"
    "blx r12\n"
    "mrs r9, cpsr\n"           // keep Nintendo's flags for the return

    // reuse this slot for c's fifth arg, keeping sp aligned
    "mov r0, r4\n"
    "mov r1, r5\n"
    "mov r2, r6\n"
    "mov r3, r7\n"
    "adr r12, PLUGIN_coin_newslistIconBaseWord\n"
    "ldr r12, [r12]\n"
    "str r12, [sp]\n"
    "ldr r12, PLUGIN_coin_newslistCopyAliasWord\n"
    "blx r12\n"

    "add sp, sp, #8\n"
    "msr cpsr_f, r9\n"
    "pop {r4-r9}\n"
    // replay Nintendo NewsList's MOV, then go back after its BL/MOV
    "mov r0, #0x40\n"
    "adr r12, PLUGIN_coin_newslistIconResumeWord\n"
    "ldr pc, [r12]\n"

    ".global PLUGIN_coin_newsListResolverEnd\n"
    "PLUGIN_coin_newsListResolverEnd:\n"

    // custom SVC stubs from Nexus3DS/Luma3DS, Rosalina/source/csvc.s
    ".global PLUGIN_coin_svcConvertVAToPA\n"
    ".type PLUGIN_coin_svcConvertVAToPA, %function\n"
    "PLUGIN_coin_svcConvertVAToPA:\n"
    "svc 0x90\n"
    "bx lr\n"

    ".global PLUGIN_coin_svcFlushEntireDataCache\n"
    ".type PLUGIN_coin_svcFlushEntireDataCache, %function\n"
    "PLUGIN_coin_svcFlushEntireDataCache:\n"
    "svc 0x92\n"
    "bx lr\n"

    ".global PLUGIN_coin_svcInvalidateEntireInstructionCache\n"
    ".type PLUGIN_coin_svcInvalidateEntireInstructionCache, %function\n"
    "PLUGIN_coin_svcInvalidateEntireInstructionCache:\n"
    "svc 0x94\n"
    "bx lr\n"

    ".global PLUGIN_coin_svcSendSyncRequest\n"
    ".type PLUGIN_coin_svcSendSyncRequest, %function\n"
    "PLUGIN_coin_svcSendSyncRequest:\n"
    "svc 0x32\n"
    "bx lr\n"
    ".ltorg\n"
);

PLUGIN_RODATA(coin) static const u32 g_costPlus3Expected[] = {
    0xE3E03018u, 0xE0812091u, 0xE1A012A1u, 0xE0020391u,
    0xE0803102u, 0xE6FC0071u, 0xE6FF2071u, 0xE350000Au,
    0x3A000004u, 0xE26C000Au, 0xE3500000u, 0xD3A00000u,
    0xE3A03000u, 0xE6FF2070u, 0xE1D400B4u,
};

PLUGIN_RODATA(coin) static const u32 g_uncappedPatch[] = {
    NOP, NOP, NOP, NOP, NOP, NOP, NOP,
    0xE1D400B4u, 0xEA000006u, 0xE3E00000u, 0xE1B00820u,
    0xE1510000u, 0x81A01000u, 0xE1C410B4u, NOP, 0xEA000054u,
};
PLUGIN_RODATA(coin) static const u32 g_coinPatch330[] = {0xE5C40012u, 0xEAFFFFA3u};
PLUGIN_RODATA(coin) static const u32 g_coinPatch340[] = {NOP, NOP};
PLUGIN_RODATA(coin) static const u32 g_coinLegacyEnterFrame[] = {0xE92D45F0u, 0xE24DD034u, 0xE3A07000u};
PLUGIN_RODATA(coin) static const u32 g_coinLegacyExitFrame[] = {0xE5C470C5u, 0xE28DD034u, 0xE8BD85F0u};
PLUGIN_RODATA(coin) static const u32 g_badgeReturnPatch[] = {0xE3A00000u, 0xE8BD8070u};
PLUGIN_RODATA(coin) static const u32 g_badgeBranchPatch[] = {0xEA000006u};

PLUGIN_CODE(coin) static u32 PLUGIN_coin_Phys(const void *ptr)
{
    return PLUGIN_coin_svcConvertVAToPA(ptr, false) | 0x80000000u;
}

PLUGIN_CODE(coin) static u32 PLUGIN_coin_PhysLocal(u32 address, u32 size)
{
    if ((address & 3u) || !size || (size & 3u) ||
        size > 0x1000u - (address & 0xFFFu))
        return 0;
    u32 first = PLUGIN_coin_Phys((const void*)address);
    u32 last = PLUGIN_coin_Phys((const void*)(address + size - 4u));
    return first > 0x80000000u && first < 0xB0000000u &&
        (first & 0xFFFu) == (address & 0xFFFu) &&
        last == first + size - 4u ? first : 0;
}

PLUGIN_CODE(coin) static void PLUGIN_coin_PatchWords(
    u8 *code,
    u32 address,
    const u32 *words,
    u32 count
)
{
    u32 *destination = (u32*)(code + address - 0x100000u);
    for (u32 i = 0; i < count; i++)
        destination[i] = words[i];
}

PLUGIN_CODE(coin) static bool PLUGIN_coin_WriteOwnCodeWord(u32 address, u32 value)
{
    u32 mapBase = 0;
    u32 mapped = 0;
    if (!COIN_MENU__MapPage(CUR_PROCESS_HANDLE, address, &mapBase, &mapped))
        return false;

    *(u32*)mapped = value;
    PLUGIN_coin_svcFlushEntireDataCache();
    COIN_MENU__UnmapPage(mapBase);
    return true;
}

PLUGIN_CODE(coin) static bool PLUGIN_coin_DecodeArmBlTarget(
    u32 instructionAddress,
    u32 instruction,
    u32 *target
)
{
    if (!target || (instruction & 0xFF000000u) != 0xEB000000u)
        return false;

    s32 imm24 = (s32)(instruction << 8) >> 8;
    s32 displacement = imm24 * 4;
    *target = (u32)((s32)(instructionAddress + 8u) + displacement);
    return true;
}

PLUGIN_CODE(coin) static bool PLUGIN_coin_MatchHomeNewsIconCall(
    u8 *code,
    u32 textSize,
    u32 offset,
    u32 *callAddress,
    u32 *originalTarget
)
{
    u32 *scan = (u32*)(code + offset);
    if (scan[0] != 0xE3A01C12u ||
        scan[1] != 0xE1A06003u ||
        scan[2] != 0xE88D0006u ||
        scan[3] != 0xE284301Cu ||
        scan[4] != 0xE1A02006u ||
        scan[5] != 0xE1A0100Cu ||
        (scan[6] & 0xFF000000u) != 0xEB000000u ||
        scan[7] != 0xE3A00040u ||
        scan[8] != 0xE3A01030u)
    {
        return false;
    }

    u32 call = 0x100000u + offset + 6u * sizeof(u32);
    u32 target = 0;
    if (!PLUGIN_coin_DecodeArmBlTarget(call, scan[6], &target) ||
        target < 0x100000u || target >= 0x100000u + textSize)
    {
        return false;
    }

    u32 resolverRaw = target - 0x100000u;
    if (textSize - resolverRaw < 9u * sizeof(u32))
        return false;

    u32 *resolver = (u32*)(code + resolverRaw);
    if (resolver[0] != 0xE92D41F0u ||
        resolver[1] != 0xE24DDD82u ||
        resolver[5] != 0xE1A07003u ||
        resolver[6] != 0xE8900060u ||
        resolver[7] != 0xE5910004u ||
        resolver[8] != 0xE5913000u)
    {
        return false;
    }

    *callAddress = call;
    *originalTarget = target;
    return true;
}

PLUGIN_CODE(coin) static bool PLUGIN_coin_HomeVeneer(bool warm, u32 address, u32 word)
{
    return warm ? *(volatile const u32*)address == word :
        PLUGIN_coin_WriteOwnCodeWord(address, word);
}

PLUGIN_CODE(coin) static bool PLUGIN_coin_CatchupAlias(bool warm, u32 start,
    u32 end, u32 physical, u32 root, u32 slot)
{
    return !(root & 3u) && root >= start && root < end &&
        PLUGIN_coin_HomeVeneer(warm, slot, physical + root - start);
}

PLUGIN_CODE(coin) static bool PLUGIN_coin_SetCatchupAliases(bool warm, u32 control)
{
    u32 start = (u32)PLUGIN_coin_catchupClosureStart;
    u32 end = (u32)PLUGIN_coin_catchupClosureEnd;
    if (end <= start)
        return false;
    u32 physical = PLUGIN_coin_PhysLocal(start, end - start);
    if (!physical)
        return false;
    return PLUGIN_coin_CatchupAlias(warm, start, end, physical,
            (u32)PLUGIN_coin_PrepareHomeCatchup, (u32)&PLUGIN_coin_prepareCatchupAlias) &&
        PLUGIN_coin_CatchupAlias(warm, start, end, physical,
            (u32)PLUGIN_coin_RetryHomeCatchup, (u32)&PLUGIN_coin_retryCatchupAlias) &&
        PLUGIN_coin_CatchupAlias(warm, start, end, physical,
            (u32)PLUGIN_coin_ApplyHomeCatchup, (u32)&PLUGIN_coin_applyCatchupAlias) &&
        PLUGIN_coin_CatchupAlias(warm, start, end, physical,
            (u32)PLUGIN_coin_FinishHomeCatchupSave, (u32)&PLUGIN_coin_finishCatchupAlias) &&
        PLUGIN_coin_HomeVeneer(warm, (u32)PLUGIN_coin_catchupArgs, control);
}

PLUGIN_CODE(coin) static bool PLUGIN_coin_PatchHomeNewsIcon(
    u8 *code,
    u32 callAddress,
    u32 originalTarget,
    bool warm
)
{
    if (!callAddress || !originalTarget)
        return false;

    u32 start = (u32)PLUGIN_coin_homeNewsResolverStart;
    u32 end = (u32)PLUGIN_coin_homeNewsResolverEnd;
    u32 hook = (u32)PLUGIN_coin_HomeNewsIconHook;
    if (end <= start || hook < start || hook >= end ||
        (u32)PLUGIN_coin_DecodeHomeIcon < start || (u32)PLUGIN_coin_DecodeHomeIcon >= end)
        return false;
    u32 physical = PLUGIN_coin_PhysLocal(start, end - start);
    u32 source = (u32)PLUGIN_coin_homeNewsIcon;
    u32 bytes = (u32)PLUGIN_coin_homeNewsIconEnd - source;
    if (!physical || bytes != COIN_HOME_ICON_RLE_BYTES)
        return false;
    u32 asset = PLUGIN_coin_PhysLocal(source, bytes);
    if (!asset || !PLUGIN_coin_HomeVeneer(warm, (u32)&PLUGIN_coin_homeNewsIconSource, asset))
        return false;

    if (!PLUGIN_coin_HomeVeneer(warm,
            (u32)&PLUGIN_coin_homeNewsIconOriginalWord,
            originalTarget) ||
        !PLUGIN_coin_HomeVeneer(warm,
            (u32)&PLUGIN_coin_homeNewsIconResumeWord,
            callAddress + 8u))
    {
        return false;
    }

    u32 patch[2] = {0xE51FF004u, physical + hook - start};
    PLUGIN_coin_PatchWords(code, callAddress, patch, 2);
    return true;
}

// check the whole stock frame, even the unused saved registers and both returns
PLUGIN_RODATA(coin) static const u32 g_coinBootFrame[] = {
    0xE92D40F0u, 0xE59F5124u, 0xE24DD034u, 0xE1A04000u, 0xE3A07000u, 0xE1A00005u,
    0xE1CD70BCu, 0xEB000000u, 0xEB000000u, 0xE28D000Cu, 0xEB000000u, 0xE1A06000u,
    0xEB000000u, 0xE1A00005u, 0xEB000000u, 0xE2160102u, 0xE3A05001u, 0x4A000024u,
    0xE1DD30BCu, 0xE28F20E0u, 0xE3A01010u, 0xE28D0010u, 0xFA000000u, 0xE58D7000u,
    0xE58D5008u, 0xE58D7004u, 0xE5940070u, 0xE3A03000u, 0xE28F20C4u, 0xE28D1010u,
    0xEB000000u, 0xE5D400C9u, 0xE3500000u, 0x1A00000Fu, 0xE5940084u, 0xE5901000u,
    0xE5912028u, 0xE3A01002u, 0xE12FFF32u, 0xE5940084u, 0xE5901000u, 0xE5911010u,
    0xE12FFF31u, 0xE5940070u, 0xE28F1090u, 0xEB000000u, 0xE5D010B7u, 0xE20110FEu,
    0xE3811001u, 0xE5C010B7u, 0xE1DD00BCu, 0xE5C450C9u, 0xE58400C4u, 0xE28DD034u,
    0xE8BD80F0u, 0xE5D400C9u, 0xE3500000u, 0x0A00000Eu, 0xE5940084u, 0xE5901000u,
    0xE5912028u, 0xE3A01005u, 0xE12FFF32u, 0xE5940084u, 0xE5901000u, 0xE5911010u,
    0xE12FFF31u, 0xE5940070u, 0xE28F1030u, 0xEB000000u, 0xE5D010B7u, 0xE20110FEu,
    0xE5C010B7u, 0xE5C470C9u, 0xE28DD034u, 0xE8BD80F0u,
};

PLUGIN_RODATA(coin) static const u32 g_coinLegacyBootFrame[] = {
    0xE92D4070u, 0xE24DD030u, 0xE3A06000u, 0xE1A04000u, 0xE1CD60BCu, 0xEB000000u,
    0xE28D000Cu, 0xEB000000u, 0xE1A05000u, 0xEB000000u, 0xE2150102u, 0xE3A05001u,
    0x4A000024u, 0xE1DD30BCu, 0xE28F20DCu, 0xE3A01010u, 0xE28D0010u, 0xFA000000u,
    0xE58D6000u, 0xE58D5008u, 0xE58D6004u, 0xE5940070u, 0xE3A03000u, 0xE28F20C0u,
    0xE28D1010u, 0xEB000000u, 0xE5D400C5u, 0xE3500000u, 0x1A00000Fu, 0xE5940084u,
    0xE5901000u, 0xE5912028u, 0xE3A01002u, 0xE12FFF32u, 0xE5940084u, 0xE5901000u,
    0xE5911010u, 0xE12FFF31u, 0xE5940070u, 0xE28F108Cu, 0xEB000000u, 0xE5D010B7u,
    0xE20110FEu, 0xE3811001u, 0xE5C010B7u, 0xE1DD00BCu, 0xE5C450C5u, 0xE58400C0u,
    0xE28DD030u, 0xE8BD8070u, 0xE5D400C5u, 0xE3500000u, 0x0A00000Eu, 0xE5940084u,
    0xE5901000u, 0xE5912028u, 0xE3A01005u, 0xE12FFF32u, 0xE5940084u, 0xE5901000u,
    0xE5911010u, 0xE12FFF31u, 0xE5940070u, 0xE28F102Cu, 0xEB000000u, 0xE5D010B7u,
    0xE20110FEu, 0xE5C010B7u, 0xE5C460C5u, 0xE28DD030u, 0xE8BD8070u,
};

// follow the boot calls to the spot where HOME remembers its main thread
PLUGIN_CODE(coin) static u32 PLUGIN_coin_LegacyMainTls(const u8 *code, u32 size, u32 rw, u32 pages,
    u32 *setterVA, u32 *callerVA)
{
    const u32 base = 0x100000u;
    const u32 *w = (const u32 *)code;
    if (!code || size < 0x24u || size > 0x7C000000u || (size & 3u) ||
        (rw & 0xfffu) || rw < base + size || !pages ||
        pages > (0xffffffffu - rw) / 0x1000u)
        return 0;

    u32 init, main, exit;
    if (!PLUGIN_coin_DecodeArmBlTarget(8u, w[2], &init) || init > size - 0x20u ||
        !PLUGIN_coin_DecodeArmBlTarget(0x1cu, w[7], &main) || main < 8u || main > size - 4u ||
        (w[8] >> 24) != 0xeau ||
        !PLUGIN_coin_DecodeArmBlTarget(0x20u, w[8] | 0x01000000u, &exit) ||
        exit != main - 8u || w[exit / 4u] != 0xef000003u ||
        w[exit / 4u + 1u] != 0xe12fff1eu || w[main / 4u] != 0xe92d4010u)
        return 0;

    // some builds call through a short wrapper, the others start with a nop
    bool wrapped = w[init / 4u] == 0xe92d4010u;
    if (wrapped)
    {
        if (w[init / 4u + 2u] != 0xe8bd4010u || w[init / 4u + 3u] != 0xe1a00000u ||
            !PLUGIN_coin_DecodeArmBlTarget(init + 4u, w[init / 4u + 1u], &init))
            return 0;
    }
    else
    {
        if (w[init / 4u] != 0xe1a00000u)
            return 0;
        init += 4u;
    }

    if (init > size - 0x1cu)
        return 0;
    const u32 *f = w + init / 4u;
    if (f[0] != 0xe92d4010u || f[5] != 0xe8bd4010u ||
        (wrapped ? f[6] != 0xe1a00000u : (f[6] >> 24) != 0xeau))
        return 0;
    u32 setter = 0;
    for (u32 i = 1; i <= 4; i++)
    {
        u32 dest;
        if (!PLUGIN_coin_DecodeArmBlTarget(init + i * 4u, f[i], &dest) || dest > size - 4u)
            return 0;
        if (i == 2)
            setter = dest;
    }
    if (setter > size - 20u)
        return 0;
    const u32 *s = w + setter / 4u;
    if (s[0] != 0xee1d0f70u || s[1] != 0xe59f1004u ||
        s[2] != 0xe5810004u || s[3] != 0xe12fff1eu)
        return 0;

    const u32 object = s[4];
    if ((object & 3u) || object < rw || object - rw > pages * 0x1000u - 8u)
        return 0;
    *setterVA = base + setter;
    *callerVA = base + init + 8u;
    return object + 4u;
}

PLUGIN_CODE(coin) __attribute__((optimize("no-jump-tables"))) static bool PLUGIN_coin_CheckBootFrame(const u8 *code, u32 size,
    u32 entry, u32 calc, u32 rw, u32 pages, u32 *init, u32 *unlock, bool legacy,
    u32 *tlsOut, u32 chain[7])
{
    const u32 base = 0x100000u;
    const u32 need = legacy ? sizeof(g_coinLegacyBootFrame) : 0x134u;
    const u32 *profile = legacy ? g_coinLegacyBootFrame : g_coinBootFrame;
    const u32 words = legacy ? sizeof(g_coinLegacyBootFrame) / sizeof(u32) : sizeof(g_coinBootFrame) / sizeof(u32);
    if (((entry | calc) & 3u) || entry < base || entry - base > size || size - (entry - base) < need ||
        calc < base + 0x37Cu || calc - base > size || size - (calc - base) < 0x718u ||
        !pages || pages > 0xFFFFFu)
        return false;

    const u32 *f = (const u32*)(code + entry - base);
    for (u32 i = 0; i < words; i++)
    {
        const u32 want = profile[i];
        const u32 mask = want == 0xEB000000u ? 0xFF000000u :
            want == 0xFA000000u ? 0xFE000000u : 0xFFFFFFFFu;
        if ((f[i] & mask) != want)
            return false;
    }
    const u32 initSite = legacy ? 0x14u : 0x20u;
    const u32 initVA = entry + initSite;
    u32 calcCall, close;
    if (!PLUGIN_coin_DecodeArmBlTarget(initVA, f[initSite / 4u], init) ||
        !PLUGIN_coin_DecodeArmBlTarget(initVA + 8u, f[initSite / 4u + 2u], &calcCall) ||
        !PLUGIN_coin_DecodeArmBlTarget(initVA + 0x10u, f[initSite / 4u + 4u], &close) ||
        *init != calc - 0x278u || calcCall != calc - 0x354u || close != calc - 0x37Cu)
        return false;

    // these three UI calls must point to the one matching function in this HOME
    u32 uiTargets[3] = {0}, uiSeen = 0;
    u32 tls = 0, tlsSetter = 0, tlsCaller = 0;
    if (!legacy)
    {
        const u32 obj = f[0x130u / 4u];
        if ((obj & 3u) || obj < rw || obj - rw > (pages << 12) - 12u)
            return false;

        u32 lock;
        if (!PLUGIN_coin_DecodeArmBlTarget(entry + 0x1Cu, f[7], &lock) ||
            !PLUGIN_coin_DecodeArmBlTarget(entry + 0x38u, f[14], unlock) ||
            *unlock < base || lock < *unlock || lock - *unlock != 0x48u ||
            lock - base > size || size - (lock - base) < 14u * sizeof(u32))
            return false;

        const u32 *take = (const u32*)(code + lock - base);
        const u32 *drop = (const u32*)(code + *unlock - base);
        if (take[0] != 0xE92D4010u || take[1] != 0xE1A04000u ||
            take[2] != 0xEE1D0F70u || take[3] != 0xE5941004u ||
            take[4] != 0xE1500001u || take[5] != 0x0A000003u ||
            take[6] != 0xE1A00004u || (take[7] >> 24) != 0xEBu ||
            take[8] != 0xEE1D0F70u || take[9] != 0xE5840004u ||
            take[10] != 0xE5940008u || take[11] != 0xE2800001u ||
            take[12] != 0xE5840008u || take[13] != 0xE8BD8010u ||
            drop[0] != 0xE5901008u || drop[1] != 0xE2511001u ||
            drop[2] != 0xE5801008u || drop[3] != 0x1A000002u ||
            drop[4] != 0xE3A01000u || drop[5] != 0xE5801004u ||
            (drop[6] >> 24) != 0xEAu || drop[7] != 0xE12FFF1Eu)
            return false;
    }
    else
    {
        // check the formatter, model update and both calls to the same UI lookup
        for (u32 i = 0; i < 4u; i++)
        {
            u32 offset = i == 0 ? 0x44u : i == 1 ? 0x64u : i == 2 ? 0xA0u : 0x100u;
            u32 word = f[offset / 4u];
            u32 target = entry + offset + 8u + (u32)(((s32)(word << 8) >> 8) * 4);
            if (!i)
                target += (word >> 23) & 2u;
            if ((target & 3u) || target < base || target - base > size - 4u)
                return false;
            if (i < 3u)
                uiTargets[i] = target;
            else if (target != uiTargets[2])
                return false;
        }
        *unlock = 0;
        tls = PLUGIN_coin_LegacyMainTls(code, size, rw, pages, &tlsSetter, &tlsCaller);
        if (!tls)
            return false;
    }

    // reject extra callers that could get around the coin gate
    const struct { u32 from, to; } expected[] = {
        {initVA, *init}, {initVA + 8u, calcCall}, {initVA + 0x10u, close},
        {calc - 0x2F4u, calc - 0x68u},
        {calc - 0x300u, calc + 0x364u},
        {calc - 0x2E8u, calc + 0x4D0u}, {calc + 0x714u, calc + 0x4D0u},
        {calc - 0x260u, calc + 0x5D0u}, {calc - 0x12Cu, calc + 0x5D0u},
        {calc + 0x458u, calc + 0x5D0u},
        {calc + 0x370u, calc - 0x1E0u}, {calc + 0x464u, calc - 0x1E0u},
        {calc + 0x708u, calc - 0x1E0u},
    };
    u32 seen = 0, first = 0, second = 0;
    const u32 edgeCount = sizeof(expected) / sizeof(*expected);
    const u32 *text = (const u32*)code;
    for (u32 i = 0; i < size / sizeof(*text); i++)
    {
        const u32 word = text[i], va = base + i * sizeof(*text);
        const bool branch = (word & 0x0E000000u) == 0x0A000000u;
        const bool blx = (word >> 28) == 0xFu;
        const u32 target = branch ? va + 8u + (u32)(((s32)(word << 8) >> 8) * 4) +
            (blx ? (word >> 23) & 2u : 0u) : word;
        if (legacy)
        {
            const u32 left = size / sizeof(*text) - i;
            const u32 *q = text + i;
            // check the TLS references while we're already walking the text
            if (word == tls || (word & ~1u) == tlsSetter ||
                (branch && (target & ~3u) - tlsSetter < 16u && va != tlsCaller))
                return false;
            if (va != tlsSetter && left >= 4u && word == 0xee1d0f70u &&
                q[1] == 0xe59f1004u && q[2] == 0xe5810004u && q[3] == 0xe12fff1eu)
                return false;
            if (word == tls - 4u && va != tlsSetter + 16u)
            {
                // only the stock allocator reader may point here too
                if (i < 6u || (uiSeen & 8u) || q[-6] != 0xe59f0010u ||
                    q[-5] != 0xe5900000u || q[-4] != 0xe5903000u ||
                    q[-3] != 0xe593300cu || q[-2] != 0xe59fe004u ||
                    q[-1] != 0xe12fff13u)
                    return false;
                uiSeen |= 8u;
            }
            u32 role = 3u;
            if (word == 0xB57CB40Fu && left >= 3u &&
                q[1] == 0xAA09000Cu && q[2] == 0xD0029000u)
                role = 0u;
            else if (word == 0xE5900038u && left >= 5u &&
                q[1] == 0xE5902000u && q[2] == 0xE592302Cu &&
                q[3] == 0xE3A02001u && q[4] == 0xE12FFF13u)
                role = 2u;
            else if (word == 0xE92D41F0u && left >= 0x78u / 4u &&
                q[1] == 0xE1A06000u && q[2] == 0xE1A07001u &&
                q[3] == 0xE1A01002u)
            {
                // the other model updater starts the same but calls a different function
                u32 child;
                if (PLUGIN_coin_DecodeArmBlTarget(va + 0x74u, q[0x74u / 4u], &child) &&
                    !(child & 3u) && child >= base && child - base <= size - 12u)
                {
                    const u32 *fn = (const u32*)(code + (child - base));
                    if (fn[0] == 0xE92D47F0u && fn[1] == 0xE1A05002u && fn[2] == 0xE24DD010u)
                        role = 1u;
                }
            }
            if (role < 3u)
            {
                if (uiTargets[role] != va || (uiSeen & (1u << role)))
                    return false;
                uiSeen |= 1u << role;
            }
            // nobody may enter a legacy frame halfway through
            if ((!branch && target == entry) ||
                (target > entry && target - entry < sizeof(g_coinLegacyBootFrame) &&
                 (!branch || va < entry || va - entry >= sizeof(g_coinLegacyBootFrame))))
                return false;
        }
        else if ((!branch && target == entry) || target == entry + 4u ||
            target == entry + 0x20u || target == entry + 0x24u ||
            target == entry + 0x34u || target == entry + 0x38u ||
            target == entry + 0xD4u || target == entry + 0xD8u ||
            target == entry + 0x128u || target == entry + 0x12Cu)
            return false;
        if (target == entry)
        {
            if ((word >> 24) != 0xEBu || i < 2u || size / sizeof(*text) - i < 5u)
                return false;
            const u32 *call = text + i;
            if (!first && call[-2] == 0xE1A00004u && call[-1] == 0xE320F000u &&
                call[1] == (legacy ? 0xE5D410A4u : 0xE5D410A8u) && call[2] == 0xE1A00004u &&
                call[3] == 0xE3510000u && call[4] == 0xE3A01000u)
                first = va;
            else if (!second && call[-2] == 0xE8BD8070u && call[-1] == 0xE1A00004u &&
                call[1] == (legacy ? 0xE58450C8u : 0xE58450D0u) && call[2] == 0xE8BD8070u)
                second = va;
            else
                return false;
        }
        if (target < calc - 0x37Cu || target > calc + 0x5D0u)
            continue;
        bool nativeEdge = false, known = false;
        for (u32 j = 0; j < edgeCount; j++)
        {
            if (target != expected[j].to)
                continue;
            nativeEdge = true;
            if (va == expected[j].from && (word >> 24) == 0xEBu &&
                !(seen & (1u << j)))
            {
                known = true;
                seen |= 1u << j;
                break;
            }
        }
        if (nativeEdge && !known)
            return false;
    }
    if (!first || second - first != 0x58u || seen != (1u << edgeCount) - 1u)
        return false;
    if (legacy)
    {
        if (uiSeen != 15u || first < base + 0x68u)
            return false;
        *tlsOut = tls;
        chain[0] = first + 4u;
        chain[1] = second + 4u;
    }
    return true;
}

// follow the stock UI frames back to process entry, not just the last coin call
PLUGIN_RODATA(coin) static const u32 g_coinAncestor0[] = {
    0xe92d4010u, 0xeb000000u, 0xeb000000u, 0xeb000000u, 0xeb000000u, 0xe3a00000u,
    0xeb000000u, 0xe28f0000u, 0xeb000000u, 0xe59f4000u, 0xe5d40000u, 0xe3500000u,
    0x1a000000u, 0xeb000000u, 0xe3500000u, 0x1a000000u, 0xeb000000u, 0xeb000000u,
    0xeb000000u, 0xe3500000u, 0x1a000017u, 0xeb000000u, 0xeb000000u, 0xeb000000u,
    0xe320f000u, 0xeb000000u, 0xe320f000u, 0xe320f000u, 0xeb000000u, 0xe3500000u,
};
PLUGIN_RODATA(coin) static const u32 g_coinAncestor1[] = {
    0xe92d4070u, 0xe59f5074u, 0xe5954004u, 0xe1a00004u, 0xeb000000u, 0xe0044000u,
    0xe5950004u, 0xeb000000u, 0xe0044000u, 0xe5950004u, 0xeb000000u, 0xe0044000u,
    0xe5950004u, 0xeb000000u, 0xe0044000u, 0xe5950004u, 0xeb000000u, 0xe0044000u,
};
PLUGIN_RODATA(coin) static const u32 g_coinAncestor2[] = {
    0xe92d41f0u, 0xe1a05000u, 0xe3a01000u, 0xe59f6094u, 0xe1a07001u, 0xe5860000u,
    0xe59f008cu, 0xe5b04004u, 0xe1540000u, 0x0a00000eu, 0xe2440004u, 0xe5860008u,
    0xeb000000u, 0xe5960008u, 0xe1a01005u, 0xeb000000u, 0xe5960008u,
};
PLUGIN_RODATA(coin) static const u32 g_coinAncestor3[] = {
    0xe92d4070u, 0xe1a04000u, 0xe5d0005cu, 0xe59f610cu, 0xe1a05001u, 0xe2400003u,
    0xe3500006u, 0x379ff100u, 0xe8bd8070u, 0x0000003cu, 0x00000054u, 0x00000080u,
    0x00000098u, 0x000000bcu, 0x000000d4u, 0xe5940000u, 0xe5901014u, 0xe1a00004u,
    0xe12fff31u, 0xe3a00004u, 0xe5c4005cu,
};
PLUGIN_RODATA(coin) static const u32 g_coinAncestor4[] = {
    0xe92d4070u, 0xe1a04000u, 0xe59f00bcu, 0xe3a05001u, 0xe5d00000u, 0xe3500000u,
    0x0a000027u, 0xe5d400a6u, 0xe3500000u, 0x1a000001u, 0xeb000000u, 0xe5c450a6u,
    0xe3a01001u, 0xe1a00004u, 0xeb000000u, 0xe3a01001u, 0xe1a00004u, 0xeb000000u,
    0xe3a01001u, 0xe1a00004u, 0xeb000000u, 0xe3a01001u, 0xe1a00004u, 0xeb000000u,
    0xe1a00004u, 0xe320f000u, 0xeb000000u, 0xe5d410a4u, 0xe1a00004u, 0xe3510000u,
    0xe3a01000u, 0x15c010a4u, 0x1b000000u, 0xe594008cu, 0xe5901000u, 0xe5911010u,
    0xe12fff31u, 0xe594008cu, 0xeddf0a0cu, 0xed900a01u, 0xe5901000u, 0xee300a60u,
    0xe591102cu, 0xe12fff31u, 0xe3a00006u, 0xe58400c8u, 0xe8bd8070u, 0xe1a00004u,
    0xeb000000u, 0xe58450c8u, 0xe8bd8070u,
};

PLUGIN_CODE(coin) __attribute__((optimize("no-jump-tables"))) static bool PLUGIN_coin_AncestorWords(const u32 *w, u32 size,
    u32 off, const u32 *profile, u32 count, u32 row, bool shorter)
{
    if (off > size || count * 4u > size - off)
        return false;
    u32 at = off;
    for (u32 j = 0; j < count; j++)
    {
        if (row == 0u && shorter && j == 17u)
            continue;
        u32 want = profile[j], x = w[at / 4u];
        if (row == 3u && j >= 9u && j <= 14u)
            x -= 0x100000u + off;
        else if ((want & 0x0fffffffu) == 0x0b000000u)
        {
            if ((x >> 24) != (want >> 24))
                return false;
            u32 dest;
            if (!PLUGIN_coin_DecodeArmBlTarget(at, (x & 0xffffffu) | 0xeb000000u, &dest) || dest > size - 4u)
                return false;
            x = want;
        }
        else if (row == 0u && (j == 7u || j == 9u))
            x &= 0xfffff000u;
        else if (row == 0u && (j == 12u || j == 15u))
        {
            // both early exits jump over the update, never into the call chain
            if ((x & 0xffffffu) != (j == 12u ? 31u : 28u) - (u32)shorter)
                return false;
            x &= 0xff000000u;
        }
        if (x != want)
            return false;
        at += 4u;
    }
    return true;
}

PLUGIN_CODE(coin) static bool PLUGIN_coin_LegacyAncestry(
    const u8 *code, u32 size, u32 out[7])
{
    const u32 base = 0x100000u;
    const u32 *w = (const u32 *)code;
    if (!code || !out || size < 0xd0u || size > 0x7c000000u || (size & 3u))
        return false;

    u32 root, ui, walker, state;
    if (!PLUGIN_coin_DecodeArmBlTarget(0x1cu, w[7], &root) || root > size - 0x78u)
        return false;
    const bool shorter = w[(root + 0x70u) / 4u] == 0xe3500000u;
    const u32 rootCall = root + (shorter ? 0x6cu : 0x70u);
    if (!PLUGIN_coin_AncestorWords(w, size, root, g_coinAncestor0, 30u, 0u, shorter) ||
        !PLUGIN_coin_DecodeArmBlTarget(rootCall, w[rootCall / 4u], &ui) ||
        !PLUGIN_coin_AncestorWords(w, size, ui, g_coinAncestor1, 18u, 1u, false) ||
        !PLUGIN_coin_DecodeArmBlTarget(ui + 0x40u, w[ui / 4u + 16u], &walker) ||
        !PLUGIN_coin_AncestorWords(w, size, walker, g_coinAncestor2, 17u, 2u, false) ||
        !PLUGIN_coin_DecodeArmBlTarget(walker + 0x3cu, w[walker / 4u + 15u], &state) ||
        !PLUGIN_coin_AncestorWords(w, size, state, g_coinAncestor3, 21u, 3u, false))
        return false;

    // the frame check already found and qualified both coin calls
    const u32 caller = out[0] - base - 0x6cu;
    if (!PLUGIN_coin_AncestorWords(w, size, caller, g_coinAncestor4, 51u, 4u, false))
        return false;

    out[2] = base + state + 0x4cu;
    out[3] = base + walker + 0x40u;
    out[4] = base + ui + 0x44u;
    out[5] = base + rootCall + 4u;
    out[6] = base + 0x20u;
    return true;
}

PLUGIN_CODE(coin) static bool PLUGIN_coin_PatchHomeMenu(
    u8 *code, u32 textSize, u32 rw, u32 rwPages, bool warm)
{
    if (!code || textSize < 0x100u)
    {
        if (!warm)
            PLUGIN_coin_ClearTransientHomePointer();
        return false;
    }

    u32 coinCalcOffset = 0;
    u32 coinUIOffset = 0;
    bool duplicateCoin = false;
    u32 preserveBadgeOffset = 0;
    u32 newsCallAddress = 0;
    u32 newsOriginalTarget = 0;
    bool newsDuplicate = false;
    bool achievementsEnabled = warm ? g_coinHomeNewsPatched : PLUGIN_coin_AchievementsEnabledForLoader();
    u32 mainEndOffset = textSize - 0x100u;
    u32 scanEndOffset = textSize - 9u * sizeof(u32);

    // one scan finds every HOME Menu site we need
    for (u32 offset = 0; offset <= scanEndOffset; offset += sizeof(u32))
    {
        u32 *scan = (u32*)(code + offset);

        if (offset < mainEndOffset)
        {
            if (scan[0] == 0xE1D431D3u &&
                scan[1] == 0xE1D421D2u &&
                scan[2] == 0xE1D411F0u &&
                scan[3] == 0xE28D0018u)
            {
                if (coinCalcOffset)
                    duplicateCoin = true;
                else
                    coinCalcOffset = offset + 0x100000u;
            }

            if ((scan[0] & 0xFFFF00F0u) == 0xE1DD00B0u &&
                (scan[1] & 0xFFFF0000u) == 0xE28F0000u &&
                scan[2] == 0xE3A01010u)
            {
                if (coinUIOffset)
                    duplicateCoin = true;
                else
                    coinUIOffset = offset + 0x100000u;
            }

            if (!preserveBadgeOffset &&
                scan[0] == 0xE5951024u &&
                scan[1] == 0xE591101Cu &&
                scan[2] == 0xE1500001u)
            {
                preserveBadgeOffset = offset + 0x100000u;
            }
        }

        if (achievementsEnabled && !newsDuplicate && scan[0] == 0xE3A01C12u)
        {
            u32 candidateCall = 0;
            u32 candidateTarget = 0;
            if (PLUGIN_coin_MatchHomeNewsIconCall(
                    code,
                    textSize,
                    offset,
                    &candidateCall,
                    &candidateTarget))
            {
                if (newsCallAddress)
                {
                    newsCallAddress = 0;
                    newsOriginalTarget = 0;
                    newsDuplicate = true;
                }
                else
                {
                    newsCallAddress = candidateCall;
                    newsOriginalTarget = candidateTarget;
                }
            }
        }
    }

    if (!coinCalcOffset || !coinUIOffset)
    {
        if (!warm)
            PLUGIN_coin_ClearTransientHomePointer();
        return false;
    }

    u32 coinCalcRaw = coinCalcOffset - 0x100000u;
    u32 coinUIRaw = coinUIOffset - 0x100000u;
    if (coinCalcRaw > textSize || textSize - coinCalcRaw < 0x350u ||
        coinUIRaw > textSize || textSize - coinUIRaw < 0x10u)
    {
        if (!warm)
            PLUGIN_coin_ClearTransientHomePointer();
        return false;
    }

    u32 *coinCalc = (u32*)(code + coinCalcRaw);
    if (coinCalcRaw < 0x300u || textSize - coinCalcRaw < 0x570u)
    {
        if (!warm)
            PLUGIN_coin_ClearTransientHomePointer();
        return false;
    }

    // HOME's load/calc/save transaction is the same in old EUR and modern builds
    u32 transaction = coinCalcOffset - 0x300u;
    u32 *loadCall = (u32*)(code + transaction - 0x100000u);
    u32 *saveCall = loadCall + 6;
    u32 loadTarget = 0;
    u32 saveTarget = 0;
    if (!PLUGIN_coin_DecodeArmBlTarget(transaction, loadCall[0], &loadTarget) ||
        loadCall[1] != 0xE1A04000u ||
        loadCall[2] != 0xE28D001Cu ||
        !PLUGIN_coin_DecodeArmBlTarget(transaction + 0x18u,
            saveCall[0], &saveTarget) ||
        saveCall[1] != 0xE1DD02B0u ||
        loadTarget != coinCalcOffset + 0x364u ||
        saveTarget != coinCalcOffset + 0x4D0u ||
        ((u32*)(code + loadTarget - 0x100000u))[0] != 0xE92D43F8u ||
        // check the second load copies the file object to r4 before replaying it
        ((u32*)(code + loadTarget - 0x100000u))[1] != 0xE1A04000u ||
        ((u32*)(code + saveTarget - 0x100000u))[0] != 0xE92D40F0u ||
        ((u32*)(code + saveTarget - 0x100000u))[1] != 0xE24DD00Cu ||
        ((u32*)(code + saveTarget - 0x100000u))[0x90u / 4u] != 0xE12FFF3Cu ||
        ((u32*)(code + saveTarget - 0x100000u))[0x94u / 4u] != 0xE1A05000u ||
        ((u32*)(code + saveTarget - 0x100000u))[0x98u / 4u] != 0xE2100102u)
    {
        if (!warm)
            PLUGIN_coin_ClearTransientHomePointer();
        return false;
    }
    if (coinCalc[0x24u / 4u] != 0xE0570005u ||
        coinCalc[0x28u / 4u] != 0xE0D80006u ||
        coinCalc[0x2Cu / 4u] != 0xE58D5028u ||
        coinCalc[0x30u / 4u] != 0xE58D6024u ||
        coinCalc[0x34u / 4u] != 0xBA00000Cu ||
        coinCalc[0x164u / 4u] != 0xE6FF0070u ||
        coinCalc[0x168u / 4u] != 0xE05EA000u ||
        coinCalc[0x16Cu / 4u] != 0xE3A03000u)
    {
        if (!warm)
            PLUGIN_coin_ClearTransientHomePointer();
        return false;
    }

    for (u32 i = 0; i < sizeof(g_costPlus3Expected) / sizeof(g_costPlus3Expected[0]); i++)
    {
        if (coinCalc[0x188u / 4u + i] != g_costPlus3Expected[i])
        {
            if (!warm)
                PLUGIN_coin_ClearTransientHomePointer();
            return false;
        }
    }

    u32 ptmWrapper1 = 0;
    u32 ptmWrapper2 = 0;
    if (coinCalc[0x84u / 4u] != 0xE1A03008u ||
        coinCalc[0x88u / 4u] != 0xE5840008u ||
        coinCalc[0x8Cu / 4u] != 0xE3A01018u ||
        coinCalc[0x90u / 4u] != 0xE28D0040u ||
        coinCalc[0xF4u / 4u] != 0xE1A03006u ||
        coinCalc[0xF8u / 4u] != 0xE1A02005u ||
        coinCalc[0xFCu / 4u] != 0xE3A01018u ||
        coinCalc[0x100u / 4u] != 0xE28D0040u ||
        !PLUGIN_coin_DecodeArmBlTarget(coinCalcOffset + 0x94u,
            coinCalc[0x94u / 4u], &ptmWrapper1) ||
        !PLUGIN_coin_DecodeArmBlTarget(coinCalcOffset + 0x104u,
            coinCalc[0x104u / 4u], &ptmWrapper2) ||
        ptmWrapper1 != ptmWrapper2 || ptmWrapper1 < 0x100000u)
    {
        if (!warm)
            PLUGIN_coin_ClearTransientHomePointer();
        return false;
    }
    u32 wrapperRaw = ptmWrapper1 - 0x100000u;
    if (wrapperRaw > textSize || textSize - wrapperRaw < 7u * sizeof(u32))
    {
        if (!warm)
            PLUGIN_coin_ClearTransientHomePointer();
        return false;
    }
    u32 *wrapper = (u32 *)(code + wrapperRaw);
    u32 ptmRequest = 0;
    if (wrapper[0] != 0xE92D4010u ||
        wrapper[2] != 0xE1B00FA0u || wrapper[3] != 0x0A000001u ||
        wrapper[4] != 0xE8BD4010u ||
        (wrapper[5] & 0xFF000000u) != 0xEA000000u ||
        wrapper[6] != 0xE8BD8010u ||
        !PLUGIN_coin_DecodeArmBlTarget(ptmWrapper1 + 4u,
            wrapper[1], &ptmRequest) || ptmRequest < 0x100000u)
    {
        if (!warm)
            PLUGIN_coin_ClearTransientHomePointer();
        return false;
    }
    u32 requestRaw = ptmRequest - 0x100000u;
    if (requestRaw > textSize || textSize - requestRaw < 9u * sizeof(u32))
    {
        if (!warm)
            PLUGIN_coin_ClearTransientHomePointer();
        return false;
    }
    u32 *request = (u32 *)(code + requestRaw);
    if (request[0] != 0xE92D4010u || request[1] != 0xEE1D4F70u ||
        request[2] != 0xE59FC034u || request[3] != 0xE5A4C080u ||
        request[4] != 0xE284E004u || request[5] != 0xE88E000Eu ||
        request[6] != 0xE3A0200Cu || request[7] != 0xE5840014u ||
        request[8] != 0xE59F0020u)
    {
        if (!warm)
            PLUGIN_coin_ClearTransientHomePointer();
        return false;
    }

    if (preserveBadgeOffset)
    {
        u32 preserveBadgeRaw = preserveBadgeOffset - 0x100000u;
        if (preserveBadgeRaw < 0x18u || preserveBadgeRaw > textSize ||
            textSize - preserveBadgeRaw < 0x38u)
        {
            preserveBadgeOffset = 0;
        }
    }

    const bool legacy = coinUIRaw >= 0x34u &&
        *(const u32*)(code + coinUIRaw - 0x34u) == g_coinLegacyBootFrame[0];
    const u32 boot = coinUIOffset - (legacy ? 0x34u : 0x48u);
    u32 bootInit, bootUnlock, tls = 0, chain[8];
    const u32 enter = PLUGIN_coin_Phys(legacy ? PLUGIN_coin_legacyEnter : PLUGIN_coin_bootEnter);
    const u32 end = PLUGIN_coin_Phys(legacy ? PLUGIN_coin_legacyEnd : PLUGIN_coin_bootEnd);
    const u32 ready = PLUGIN_coin_Phys(PLUGIN_coin_bootReady);
    if ((legacy && duplicateCoin) || coinUIRaw < (legacy ? 0x34u : 0x48u) ||
        !PLUGIN_coin_CheckBootFrame(code, textSize, boot, coinCalcOffset, rw, rwPages,
            &bootInit, &bootUnlock, legacy, &tls, chain) ||
        enter <= 0x80000000u || enter >= 0xB0000000u || (enter & 3u) ||
        end <= 0x80000000u || end >= 0xB0000000u || (end & 3u) ||
        ready <= 0x80000000u || ready >= 0xB0000000u || (ready & 3u))
    {
        if (!warm)
            PLUGIN_coin_ClearTransientHomePointer();
        return false;
    }

    if (legacy)
    {
        const u32 start = (u32)PLUGIN_coin_pageGate, endVA = (u32)PLUGIN_coin_pageGateEnd;
        const u32 alias = endVA > start ? PLUGIN_coin_PhysLocal(start, endVA - start) : 0;
        bootUnlock = PLUGIN_coin_Phys(PLUGIN_coin_legacyNoUnlock);
        if (!alias || !PLUGIN_coin_LegacyAncestry(code, textSize, chain))
            goto invalidLegacy;
        const u32 roots[] = {enter, end, bootUnlock};
        const u32 first = (u32)PLUGIN_coin_legacyWords;
        for (u32 i = 0; i < sizeof(roots) / sizeof(roots[0]); i++)
            if ((roots[i] & 3u) || roots[i] < alias || roots[i] - alias > endVA - start - 4u)
                goto invalidLegacy;
        // the literal block has to fit inside the Gate page checked above
        if ((first & 3u) || first < start || first > endVA ||
            endVA - first < sizeof(PLUGIN_coin_legacyWords))
            goto invalidLegacy;
        // the second caller was checked already. the adapter gets it from the first
        chain[1] = chain[0];
        chain[0] = tls;
        chain[7] = coinCalcOffset - 0x37Cu;
        if (warm)
        {
            const volatile u32 *words = PLUGIN_coin_legacyWords;
            for (u32 i = 0; i < 8u; i++)
                if (words[i] != chain[i])
                    goto invalidLegacy;
        }
        else
        {
            // set up all eight words while the page is mapped
            u32 mapBase = 0, mapped = 0;
            if (!COIN_MENU__MapPage(CUR_PROCESS_HANDLE, first, &mapBase, &mapped))
                goto invalidLegacy;
            volatile u32 *words = (volatile u32*)mapped;
            for (u32 i = 0; i < 8u; i++)
                words[i] = chain[i];
            PLUGIN_coin_svcFlushEntireDataCache();
            COIN_MENU__UnmapPage(mapBase);
        }
    }

    if (!PLUGIN_coin_HomeVeneer(warm, (u32)&PLUGIN_coin_bootInit, bootInit) ||
        !PLUGIN_coin_HomeVeneer(warm, (u32)&PLUGIN_coin_bootUnlock, bootUnlock) ||
        !PLUGIN_coin_HomeVeneer(warm, (u32)&PLUGIN_coin_bootCalc, boot + (legacy ? 0x1Cu : 0x28u)) ||
        !PLUGIN_coin_HomeVeneer(warm, (u32)&PLUGIN_coin_bootPresent, boot + (legacy ? 0x28u : 0x3Cu)))
    {
invalidLegacy:
        if (!warm)
            PLUGIN_coin_ClearTransientHomePointer();
        return false;
    }

    u32 homePointer = coinCalcOffset + 0x3Cu;
    if (!PLUGIN_coin_HomeVeneer(warm, (u32)&PLUGIN_coin_homeUIReturn, coinUIOffset + 0x10u) ||
        !PLUGIN_coin_HomeVeneer(warm, (u32)&PLUGIN_coin_homePtr, homePointer) ||
        !PLUGIN_coin_HomeVeneer(warm, (u32)&PLUGIN_coin_homePtmHistoryFunction,
            ptmRequest))
    {
        if (!warm)
            PLUGIN_coin_ClearTransientHomePointer();
        return false;
    }

    const u32 controlAddress = (u32)&PLUGIN_coin_handoffControl;
    const u32 controlAlias = PLUGIN_coin_Phys(&PLUGIN_coin_handoffControl);
    const u32 controlLastOffset = COIN_HOME_WORDS * sizeof(u32) - 1u;
    if ((controlAlias & 3u) || controlAlias <= 0x80000000u ||
        controlAlias >= 0xB0000000u - controlLastOffset ||
        ((controlAlias ^ (controlAlias + controlLastOffset)) & ~0xFFFu) ||
        ((u32)&PLUGIN_coin_dat & ~0xFFFu) !=
            ((controlAddress + controlLastOffset) & ~0xFFFu) ||
        (warm && (volatile u32*)controlAlias != g_coinLifecycleControl))
    {
        if (!warm)
            PLUGIN_coin_ClearTransientHomePointer();
        return false;
    }

    const u32 aStart = (u32)&PLUGIN_coin_dat;
    const u32 aEnd = (u32)PLUGIN_coin_pageAccountingEnd;
    const u32 gStart = (u32)PLUGIN_coin_pageGate;
    const u32 gEnd = (u32)PLUGIN_coin_pageGateEnd;
    const u32 aAlias = aEnd > aStart ? PLUGIN_coin_PhysLocal(aStart, aEnd - aStart) : 0;
    const u32 gAlias = gEnd > gStart ? PLUGIN_coin_PhysLocal(gStart, gEnd - gStart) : 0;
    if (!aAlias || !gAlias || aAlias == gAlias ||
        controlAddress < aStart || controlAddress >= aEnd ||
        controlLastOffset >= aEnd - controlAddress ||
        controlAlias != aAlias + controlAddress - aStart ||
        (u32)&PLUGIN_coin_gateControl != gStart ||
        (u32)&PLUGIN_coin_gateHomePtr != gStart + 4u ||
        !PLUGIN_coin_HomeVeneer(warm, (u32)&PLUGIN_coin_gateControl, controlAlias) ||
        !PLUGIN_coin_HomeVeneer(warm, (u32)&PLUGIN_coin_gateHomePtr, homePointer) ||
        !PLUGIN_coin_SetCatchupAliases(warm, controlAlias))
    {
        if (!warm)
            PLUGIN_coin_ClearTransientHomePointer();
        return false;
    }

    if (!PLUGIN_coin_HomeVeneer(warm, (u32)&PLUGIN_coin_accountingLoadTarget, loadTarget + 8u) ||
        !PLUGIN_coin_HomeVeneer(warm,
            (u32)&PLUGIN_coin_accountingLoadPrologue2,
            ((u32*)(code + loadTarget - 0x100000u))[1]) ||
        !PLUGIN_coin_HomeVeneer(warm, (u32)&PLUGIN_coin_accountingSaveTarget, saveTarget + 8u) ||
        !PLUGIN_coin_HomeVeneer(warm, (u32)&PLUGIN_coin_accountingWriteReturn,
            saveTarget + 0x9Cu))
    {
        if (!warm)
            PLUGIN_coin_ClearTransientHomePointer();
        return false;
    }

    if (!warm)
    {
        u32 stateMapBase = 0, stateMapped = 0;
        if (!COIN_MENU__MapPage(CUR_PROCESS_HANDLE, (u32)&PLUGIN_coin_dat,
                &stateMapBase, &stateMapped))
        {
            PLUGIN_coin_ClearTransientHomePointer();
            return false;
        }

        const u32 stateDelta = stateMapped - (u32)&PLUGIN_coin_dat;
        u32 *mapped = (u32*)(controlAddress + stateDelta);
        for (u32 i = 0; i < COIN_HOME_WORDS; i++)
            ((volatile u32*)mapped)[i] = 0;
        const bool seeded = PLUGIN_coin_InitializeHomeMenuState(
            (u16*)stateMapped, (u32*)((u32)PLUGIN_coin_bin + stateDelta),
            (u16*)((u32)PLUGIN_coin_change + stateDelta), homePointer, &mapped[7]);
        if (seeded)
        {
            mapped[COIN_HOME_ACTIVE_DAT] = PLUGIN_coin_Phys(&PLUGIN_coin_dat);
            mapped[COIN_HOME_ACTIVE_BIN] = PLUGIN_coin_Phys(PLUGIN_coin_bin);
            mapped[COIN_HOME_ACTIVE_CHANGE] = PLUGIN_coin_Phys(PLUGIN_coin_change);
            mapped[COIN_HOME_BOOT_EPOCH] = 1u;
            mapped[V4_ABI] = V4_MAGIC;
        }
        PLUGIN_coin_svcFlushEntireDataCache();
        COIN_MENU__UnmapPage(stateMapBase);
        if (!seeded)
        {
            PLUGIN_coin_ClearTransientHomePointer();
            return false;
        }
        g_coinLifecycleControl = (volatile u32*)controlAlias;
    }

    const bool newsFound = !newsDuplicate && newsCallAddress;
    if (warm)
    {
        if (g_coinHomeNewsPatched && (!newsFound ||
                !PLUGIN_coin_PatchHomeNewsIcon(code, newsCallAddress, newsOriginalTarget, true)))
            return false;
    }
    else
        g_coinHomeNewsPatched = achievementsEnabled && newsFound &&
            PLUGIN_coin_PatchHomeNewsIcon(code, newsCallAddress, newsOriginalTarget, false);

    u32 writePatch[2] = {0xE51FF004u,
        PLUGIN_coin_Phys(PLUGIN_coin_accountingWriteHook)};
    PLUGIN_coin_PatchWords(code, saveTarget + 0x94u, writePatch, 2u);

    // hook both shared load/save helpers so init and regular saves see the same state
    u32 accountingPatch[2] = {0xE51FF004u, PLUGIN_coin_Phys(PLUGIN_coin_accountingLoadHook)};
    PLUGIN_coin_PatchWords(code, loadTarget, accountingPatch, 2);
    accountingPatch[1] = PLUGIN_coin_Phys(PLUGIN_coin_accountingSaveHook);
    PLUGIN_coin_PatchWords(code, saveTarget, accountingPatch, 2);

    u32 patch[2] = {0xE51FF004u, PLUGIN_coin_Phys(PLUGIN_coin_homeLoaderPatch)};
    PLUGIN_coin_PatchWords(code, coinCalcOffset + 0x348u, patch, 2);

    patch[1] = PLUGIN_coin_Phys(PLUGIN_coin_rtcDayGateHook);
    PLUGIN_coin_PatchWords(code, coinCalcOffset + 0x24u, patch, 2);

    patch[1] = PLUGIN_coin_Phys(PLUGIN_coin_homeLoaderUIHook);
    PLUGIN_coin_PatchWords(code, coinUIOffset + 0x8u, patch, 2);

    u32 pointerBlock[13] = {
        0xEA000005u,
        PLUGIN_coin_Phys(&PLUGIN_coin_dat),
        PLUGIN_coin_Phys(PLUGIN_coin_bin),
        PLUGIN_coin_Phys(PLUGIN_coin_change),
        0x0061004Du,
        0x00650078u,
        0x00000064u,
        0xE51FF004u,
        PLUGIN_coin_Phys(PLUGIN_coin_preCoinHook),
        0xEA000001u,
        PLUGIN_coin_Phys(&PLUGIN_coin_handoffControl),
        g_coinAllocated + 1u, // this HOME keeps the same ID until it exits
        0xEA00001Au,
    };

    PLUGIN_coin_PatchWords(code, coinCalcOffset + 0x38u, pointerBlock, 13);

    u32 historyDiagPatch[3] = {
        NOP, // keep the full saved boundary, even past 65k steps
        0xE51FF004u,
        PLUGIN_coin_Phys(PLUGIN_coin_historyDiagHook),
    };
    PLUGIN_coin_PatchWords(code, coinCalcOffset + 0x164u, historyDiagPatch, 3);

    u32 costPlus3Patch[2] = {0xE51FF004u, PLUGIN_coin_Phys(PLUGIN_coin_costPlus3Hook)};
    PLUGIN_coin_PatchWords(code, coinCalcOffset + 0x188u, costPlus3Patch, 2);

    PLUGIN_coin_PatchWords(code, coinCalcOffset + 0x1A4u, g_uncappedPatch, 16);
    PLUGIN_coin_PatchWords(code, coinCalcOffset + 0x330u, g_coinPatch330, 2);
    PLUGIN_coin_PatchWords(code, coinCalcOffset + 0x340u, g_coinPatch340, 2);

    if (preserveBadgeOffset)
    {
        PLUGIN_coin_PatchWords(code, preserveBadgeOffset - 0x18u, g_badgeReturnPatch, 2);
        PLUGIN_coin_PatchWords(code, preserveBadgeOffset + 0x34u, g_badgeBranchPatch, 1);
    }

    const u32 enterPatch[] = {0xE51FF004u, enter};
    const u32 endPatch[] = {0xE51FF004u, end};
    const u32 readyPatch[] = {0xE51FF004u, ready};
    const u32 frameIn = 0xE92D45F0u, frameOut = 0xE8BD85F0u;
    if (legacy)
    {
        // use the same 80-byte frame without taking the newer HOME lock
        const u32 halfword = 0xE1CD70BCu, result = 0xE2160102u;
        const u32 clearFirst = 0xE58D7000u, clearSecond = 0xE58D7004u;
        PLUGIN_coin_PatchWords(code, boot, g_coinLegacyEnterFrame, 3u);
        PLUGIN_coin_PatchWords(code, boot + 0x10u, &halfword, 1u);
        PLUGIN_coin_PatchWords(code, boot + 0x14u, enterPatch, 2u);
        PLUGIN_coin_PatchWords(code, boot + 0x20u, endPatch, 2u);
        PLUGIN_coin_PatchWords(code, boot + 0x28u, &result, 1u);
        PLUGIN_coin_PatchWords(code, boot + 0x48u, &clearFirst, 1u);
        PLUGIN_coin_PatchWords(code, boot + 0x50u, &clearSecond, 1u);
        PLUGIN_coin_PatchWords(code, boot + 0xC0u, readyPatch, 2u);
        PLUGIN_coin_PatchWords(code, boot + 0x110u, g_coinLegacyExitFrame, 3u);
    }
    else
    {
        PLUGIN_coin_PatchWords(code, boot, &frameIn, 1u);
        PLUGIN_coin_PatchWords(code, boot + 0x20u, enterPatch, 2u);
        PLUGIN_coin_PatchWords(code, boot + 0x34u, endPatch, 2u);
        PLUGIN_coin_PatchWords(code, boot + 0xD4u, readyPatch, 2u);
        PLUGIN_coin_PatchWords(code, boot + 0x12Cu, &frameOut, 1u);
    }
    PLUGIN_coin_svcFlushEntireDataCache();
    PLUGIN_coin_svcInvalidateEntireInstructionCache();
    return true;
}

PLUGIN_RODATA(coin) static const char g_coinNewslistIconPath[] = "/luma/coinachv/icn.bin";

PLUGIN_RODATA(coin) static const u32 g_coinNewslistResolverPrefix[24] = {
    0xE92D41F0u, 0xE24DDD82u, 0xE1A04000u, 0xE28D0A02u,
    0xE2800098u, 0xE1A07003u, 0xE8900060u, 0xE5910004u,
    0xE5913000u, 0xE1931000u, 0x1A000017u, 0xE5940010u,
    0xE1A02005u, 0xE3500000u, 0x0A000009u, 0xE3520C12u,
    0xE3A00C12u, 0x21A02000u, 0xE5862000u, 0xE5940010u,
    0xE28DDD82u, 0xE2801D12u, 0xE1A00007u, 0xE8BD41F0u,
};

// Loader has GetProcessInfo, but its host image doesn't export the wrapper
PLUGIN_CODE(coin) __attribute__((naked,noipa)) static Result PLUGIN_coin_GetLaunchTitle(
    u64 *title __attribute__((unused)), Handle process __attribute__((unused)))
{
    __asm__("push {r0}\n" "mov r2, #0x10000\n" "add r2, r2, #1\n"
            "svc 0x2b\n" "pop {r3}\n" "stm r3, {r1,r2}\n" "bx lr\n");
}

PLUGIN_CODE(coin) static void PLUGIN_coin_Revoke(u8 status)
{
    volatile u32 *s = g_coinLifecycleControl;
    if (s)
    {
        s[V4_REQ] = 0;
        __dmb();
        s[COIN_HOME_PID] = 0;
        s[V4_QUARANTINED] = 1;
        __dmb();
    }
    g_coinHomeLaunch = status;
}

PLUGIN_CODE(coin) static void PLUGIN_coin_Publish(u32 pid)
{
    volatile u32 *s = g_coinLifecycleControl;
    const u32 id = g_coinAllocated;
    s[V4_REQ] = 0;
    __dmb();
    s[COIN_HOME_PID] = pid;
    if (!s[V4_DELEGATED])
    {
        // read both busy flags together so we don't mix two different moments
        const u32 busy = s[COIN_HOME_NATIVE_BUSY];
        __dmb();
        if (!busy && !s[63] && !s[0] && !s[24] &&
            s[COIN_HOME_BOOT_EPOCH] && !s[COIN_HOME_SEALED])
            s[V4_GRANT] = id;
        else
            s[V4_DELEGATED] = 1;
    }
    __dmb();
    s[V4_REQ] = id;
    __dmb();
}

PLUGIN_CODE(coin) bool PLUGIN_coin_PrepareHomeMenu(PluginMenuLoaderContext *context)
{
    if (!context || g_coinHomeLaunch >= HOME_UNTRACKED)
        return false;

    // return true even for stock HOME so processCreated still tells us if it starts
    g_coinLaunchTitle = context->titleId;
    g_coinHomeLaunch = HOME_OBSERVE;
    const bool warm = g_coinHomeTitle != 0;
    if (g_coinAllocated == 0xffffffffu)
        return true; // don't reuse an ID an old HOME might still have

    if (!context->codeSet || !context->code || !context->textSize ||
        context->textSize > context->codeSize || context->textSize > 0xFFE00000u ||
        context->codeSet->text_addr != 0x100000u ||
        (warm && (context->titleId != g_coinHomeTitle ||
            context->titleVersion != g_coinHomeVersion ||
            context->textSize != g_coinHomeTextSize ||
            context->codeSet->rw_addr != g_coinHomeRw ||
            context->codeSet->rw_size_total != g_coinHomeRwPages)) ||
        !PLUGIN_coin_PatchHomeMenu(context->code, context->textSize,
            context->codeSet->rw_addr, context->codeSet->rw_size_total, warm))
        return true;
    if (!warm)
    {
        g_coinHomeTitle = context->titleId;
        g_coinHomeVersion = context->titleVersion;
        g_coinHomeTextSize = context->textSize;
        g_coinHomeRw = context->codeSet->rw_addr;
        g_coinHomeRwPages = context->codeSet->rw_size_total;
    }
    ++g_coinAllocated;
    g_coinHomeLaunch = HOME_PATCHED;
    return true;
}

PLUGIN_CODE(coin) void PLUGIN_coin_HomeProcessCreated(PluginMenuLoaderContext *context)
{
    if ((g_coinHomeLaunch != HOME_PATCHED && g_coinHomeLaunch != HOME_OBSERVE) ||
        !context || !context->process || context->titleId != g_coinLaunchTitle)
        return;

    for (u32 i = 0; i < 2; i++)
    {
        u64 title;
        if (R_FAILED(PLUGIN_coin_GetLaunchTitle(&title, context->process)))
            continue;
        if (title != g_coinLaunchTitle)
            return; // wrong title, leave this launch for its own callback
        if (g_coinHomeLaunch == HOME_OBSERVE)
        {
            // stock HOME can change gamecoin.dat without updating our wallet
            PLUGIN_coin_Revoke(HOME_STOCK);
            return;
        }

        u32 pid;
        if (R_FAILED(COIN_HOST__svcGetProcessId(&pid, context->process)) || !pid)
            continue;
        if (!g_coinLifecycleControl || g_coinLifecycleControl[V4_ABI] != V4_MAGIC ||
            g_coinLifecycleControl[V4_QUARANTINED])
        {
            PLUGIN_coin_Revoke(HOME_UNTRACKED);
            return;
        }
        PLUGIN_coin_Publish(pid);
        g_coinHomeLaunch = HOME_IDLE;
        return;
    }
    PLUGIN_coin_Revoke(HOME_UNTRACKED);
}

// start the quick Settings request check once its patched process exists
PLUGIN_CODE(coin) void PLUGIN_coin_SettingsProcessCreated(PluginMenuLoaderContext *context)
{
    if (!context || !context->process || !COIN_MENU__BridgeSend)
        return;

    (void)COIN_MENU__BridgeSend(0x6E696F63u, 0x53455401u, NULL, 0u);
}

PLUGIN_CODE(coin) bool PLUGIN_coin_PrepareSettings(PluginMenuLoaderContext *context)
{
    if (!context || !context->codeSet || !context->code ||
        context->textSize < 128u ||
        (context->codeSet->text_addr & 3u) != 0u ||
        context->codeSet->text_addr + context->textSize < context->codeSet->text_addr ||
        ((u32)&PLUGIN_coin_dat & ~0xFFFu) !=
            (((u32)&PLUGIN_coin_handoffControl + COIN_HOME_WORDS * sizeof(u32) - 1u) & ~0xFFFu))
        return false;

    // Settings follows one load -> PTM checkpoint -> save path, with BL/CMP displaced
    const u32 *text = (const u32*)context->code;
    u32 textAddress = context->codeSet->text_addr;
    u32 count = context->textSize / sizeof(u32);
    u32 found = 0;
    u32 saveTarget = 0;
    for (u32 i = 25u; i + 5u < count; i++)
    {
        if (text[i] != 0xE28D101Cu || text[i + 1u] != 0xE1A0000Du ||
            text[i + 3u] != 0xE3540000u || text[i + 4u] != 0x0A000006u ||
            text[i - 24u] != 0xE92D4010u ||
            text[i - 23u] != 0xE24DD030u ||
            text[i - 3u] != 0xE1A04000u ||
            text[i - 2u] != 0xE28D001Cu ||
            (text[i - 1u] & 0xFF000000u) != 0xEB000000u)
            continue;

        u32 address = textAddress + i * sizeof(u32);
        u32 target = 0;
        if (!PLUGIN_coin_DecodeArmBlTarget(address + 8u, text[i + 2u], &target) ||
            target < textAddress || target - textAddress >
                context->textSize - 4u * sizeof(u32))
            continue;

        const u32 *save = text + (target - textAddress) / sizeof(u32);
        if (save[0] != 0xE92D40F0u || save[1] != 0xE24DD00Cu ||
            save[2] != 0xE3A06000u || save[3] != 0xE1A04000u)
            continue;

        if (found)
            return false;
        found = address + 8u;
        saveTarget = target;
    }
    if (!found ||
        !PLUGIN_coin_WriteOwnCodeWord((u32)&PLUGIN_coin_settingsSaveTarget, saveTarget) ||
        !PLUGIN_coin_WriteOwnCodeWord((u32)&PLUGIN_coin_settingsSaveReturn, found + 8u))
        return false;

    u32 patch[2] = {0xE51FF004u, PLUGIN_coin_Phys(PLUGIN_coin_settingsSaveHook)};
    PLUGIN_coin_PatchWords(context->code, found, patch, 2u);
    PLUGIN_coin_svcFlushEntireDataCache();
    return true;
}

PLUGIN_CODE(coin) static bool PLUGIN_coin_MatchNewslistIconCall(
    volatile const u32 *code,
    u32 wordCount,
    u32 index,
    u32 textAddress,
    u32 textSize,
    u32 *originalTarget
)
{
    // USA 7.0 and current EUR share this full resolver call shape
    if (!code || !originalTarget || index < 11u || index + 12u >= wordCount)
        return false;

    volatile const u32 *site = code + index;
    if (site[-11] != 0xE92D4010u ||
        site[-10] != 0xE24DD010u ||
        site[-9]  != 0xE1A04000u ||
        site[-8]  != 0xE3A00000u ||
        site[-7]  != 0xE58D000Cu ||
        site[-6]  != 0xE59F0044u ||
        site[-5]  != 0xE28DC00Cu ||
        site[-4]  != 0xE3A03C12u ||
        site[-3]  != 0xE5900000u ||
        site[-2]  != 0xE88D1008u ||
        site[-1]  != 0xE284301Cu ||
        (site[0] & 0xFF000000u) != 0xEB000000u ||
        site[1]  != 0xE3A00040u ||
        site[2]  != 0xE3A01030u ||
        site[3]  != 0xE1A03001u ||
        site[4]  != 0xE58D0004u ||
        site[5]  != 0xE58D1000u ||
        site[6]  != 0xE58D0008u ||
        site[7]  != 0xE3A02C12u ||
        site[8]  != 0xE284101Cu ||
        site[9]  != 0xE1A00004u ||
        (site[10] & 0xFF000000u) != 0xEB000000u ||
        site[11] != 0xE28DD010u ||
        site[12] != 0xE8BD8010u)
    {
        return false;
    }

    u32 siteAddress = textAddress + index * sizeof(u32);
    u32 target = 0;
    if (!PLUGIN_coin_DecodeArmBlTarget(siteAddress, site[0], &target) ||
        target < textAddress ||
        target - textAddress > textSize - 24u * sizeof(u32) ||
        ((target - textAddress) & 3u))
    {
        return false;
    }

    // first 0x60 bytes match on the USA 7.0 and current EUR dumps
    volatile const u32 *resolver = code + (target - textAddress) / sizeof(u32);
    for (u32 i = 0; i < sizeof(g_coinNewslistResolverPrefix) / sizeof(g_coinNewslistResolverPrefix[0]); i++)
    {
        if (resolver[i] != g_coinNewslistResolverPrefix[i])
            return false;
    }

    *originalTarget = target;
    return true;
}

PLUGIN_CODE(coin) static bool PLUGIN_coin_FindNewslistIconCall(
    const CodeSetHeader *header,
    volatile const u32 *text,
    u32 *hookAddress,
    u32 *originalTarget
)
{
    if (!header || !text || !hookAddress || !originalTarget ||
        !header->text_size_total ||
        header->text_size_total > 0xFFFFFFFFu / 0x1000u)
    {
        return false;
    }

    u32 textSize = header->text_size_total * 0x1000u;
    if ((header->text_addr & 3u) || header->text_addr > 0xFFFFFFFFu - textSize)
        return false;

    u32 wordCount = textSize / sizeof(u32);
    u32 foundAddress = 0;
    u32 foundTarget = 0;

    for (u32 i = 11u; i + 12u < wordCount; i++)
    {
        u32 target = 0;
        if (!PLUGIN_coin_MatchNewslistIconCall(
                text,
                wordCount,
                i,
                header->text_addr,
                textSize,
                &target))
        {
            continue;
        }

        // more than one match = dont patch
        if (foundAddress)
            return false;

        foundAddress = header->text_addr + i * sizeof(u32);
        foundTarget = target;
    }

    if (!foundAddress)
        return false;

    *hookAddress = foundAddress;
    *originalTarget = foundTarget;
    return true;
}

PLUGIN_CODE(coin) static bool PLUGIN_coin_SetNewslistHookWords(
    u32 iconBase,
    u32 originalTarget,
    u32 resumeAddress
)
{
    // iconBase stays zero until the target pages are filled
    return originalTarget && resumeAddress &&
        PLUGIN_coin_WriteOwnCodeWord(
            (u32)&PLUGIN_coin_newslistIconBaseWord,
            iconBase
        ) &&
        PLUGIN_coin_WriteOwnCodeWord(
            (u32)&PLUGIN_coin_newslistIconOriginalWord,
            originalTarget
        ) &&
        PLUGIN_coin_WriteOwnCodeWord(
            (u32)&PLUGIN_coin_newslistIconResumeWord,
            resumeAddress
        );
}

PLUGIN_CODE(coin) bool PLUGIN_coin_PrepareNewsList(
    PluginMenuLoaderContext *context
)
{
    CodeSetHeader *header;
    volatile u32 *text;

    g_coinNewslistIconBase = 0;
    if (!context || !context->codeSet || !context->code ||
        !PLUGIN_coin_AchievementsEnabledForLoader())
    {
        return false;
    }

    header = context->codeSet;
    text = (volatile u32 *)context->code;

    u32 hookAddress = 0;
    u32 originalTarget = 0;
    if (!PLUGIN_coin_FindNewslistIconCall(
            header,
            text,
            &hookAddress,
            &originalTarget))
    {
        return false;
    }

    if (header->rw_size_total > 0xFFFFFFFFu / 0x1000u ||
        header->rw_size_total > 0xFFFFFFFFu - COIN_NEWSLIST_ICON_PAGES)
    {
        return false;
    }

    u32 textSize = header->text_size_total * 0x1000u;
    if (hookAddress < header->text_addr ||
        hookAddress - header->text_addr > textSize - 2u * sizeof(u32))
    {
        return false;
    }

    u32 rwSize = header->rw_size_total * 0x1000u;
    if (header->rw_addr > 0xFFFFFFFFu - rwSize)
        return false;

    u32 iconBase = header->rw_addr + rwSize;
    if (!iconBase || iconBase > 0xFFFFFFFFu - COIN_NEWSLIST_ICON_ALLOC_SIZE)
        return false;

    // patch the writable CodeSet source before svcCreateCodeSet makes RX text
    u32 hookIndex = (hookAddress - header->text_addr) / sizeof(u32);
    volatile u32 *site = text + hookIndex;
    u32 decodedTarget = 0;
    if (!PLUGIN_coin_DecodeArmBlTarget(hookAddress, site[0], &decodedTarget) ||
        decodedTarget != originalTarget ||
        site[1] != 0xE3A00040u)
    {
        return false;
    }

    u32 start = (u32)PLUGIN_coin_newsListResolverStart;
    u32 end = (u32)PLUGIN_coin_newsListResolverEnd;
    u32 hook = (u32)PLUGIN_coin_NewslistIconHook;
    u32 copy = (u32)PLUGIN_coin_CopyNewslistIcon;
    u32 copyEnd = (u32)PLUGIN_coin_copyNewslistEnd;
    u32 resolver = end > start ? PLUGIN_coin_PhysLocal(start, end - start) : 0;
    u32 target = copyEnd > copy ? PLUGIN_coin_PhysLocal(copy, copyEnd - copy) : 0;
    if (!resolver || !target || hook < start || hook >= end ||
        !PLUGIN_coin_WriteOwnCodeWord((u32)&PLUGIN_coin_newslistCopyAliasWord, target))
        return false;

    // zero iconBase is the safe Nintendo-resolver fallback until assets are loaded
    if (!PLUGIN_coin_SetNewslistHookWords(
            0,
            originalTarget,
            hookAddress + 2u * sizeof(u32)))
    {
        return false;
    }

    site[0] = 0xE51FF004u;
    site[1] = resolver + hook - start;
    PLUGIN_coin_svcFlushEntireDataCache();

    // these extra icon pages belong to the NewsList applet
    header->rw_size_total += COIN_NEWSLIST_ICON_PAGES;
    g_coinNewslistIconBase = iconBase;
    return true;
}

PLUGIN_CODE(coin) static bool PLUGIN_coin_LoadNewslistIcons(Handle process, u32 iconBase)
{
    u32 scratch = 0;
    if (!COIN_MENU__TempAlloc(COIN_NEWSLIST_ICON_ALLOC_SIZE, &scratch))
        return false;

    bool ok = false;
    FS_Archive sd;
    Handle file = 0;
    Result rc = COIN_HOST__FSUSER_OpenArchive(
        &sd,
        ARCHIVE_SDMC,
        COIN_HOST__fsMakePath(PATH_EMPTY, NULL)
    );

    if (R_SUCCEEDED(rc))
    {
        rc = COIN_HOST__FSUSER_OpenFile(
            &file,
            sd,
            COIN_HOST__fsMakePath(PATH_ASCII, g_coinNewslistIconPath),
            FS_OPEN_READ,
            0
        );
        if (R_SUCCEEDED(rc))
        {
            // header + four icons + EOF probe in one read
            u32 read = 0;
            u32 wanted = (2u * sizeof(u32)) + COIN_NEWSLIST_ICON_PACK_SIZE + 1u;
            rc = COIN_HOST__FSFILE_Read(file, &read, 0, (void*)scratch, wanted);
            if (R_SUCCEEDED(rc) &&
                read == (2u * sizeof(u32)) + COIN_NEWSLIST_ICON_PACK_SIZE)
            {
                const u32 *assetHeader = (const u32*)scratch;
                ok = assetHeader[0] == COIN_ASSET_VERSION_MAGIC;
            }
            COIN_HOST__FSFILE_Close(file);
        }
        COIN_HOST__FSUSER_CloseArchive(sd);
    }

    if (ok)
    {
        u32 remaining = (2u * sizeof(u32)) + COIN_NEWSLIST_ICON_PACK_SIZE;
        for (u32 page = 0; page < COIN_NEWSLIST_ICON_PAGES; page++)
        {
            u32 mapBase = 0;
            u32 mapped = 0;
            if (!COIN_MENU__MapPage(process, iconBase + page * 0x1000u,
                    &mapBase, &mapped))
            {
                ok = false;
                break;
            }
            u32 length = remaining < 0x1000u ? remaining : 0x1000u;
            const u8 *source = (const u8*)scratch + page * 0x1000u;
            volatile u8 *target = (volatile u8*)mapped;
            for (u32 i = 0; i < length; i++)
                target[i] = source[i];
            PLUGIN_coin_svcFlushEntireDataCache();
            COIN_MENU__UnmapPage(mapBase);
            remaining -= length;
        }
    }
    COIN_MENU__TempFree(scratch, COIN_NEWSLIST_ICON_ALLOC_SIZE);
    return ok;
}

PLUGIN_CODE(coin) void PLUGIN_coin_NewsListProcessCreated(
    PluginMenuLoaderContext *context
)
{
    u32 iconBase = g_coinNewslistIconBase;
    g_coinNewslistIconBase = 0;

    if (!context || !context->process || !iconBase)
        return;

    // process isnt started yet, fill its icon pages before publishing iconBase
    if (PLUGIN_coin_LoadNewslistIcons(context->process, iconBase))
    {
        (void)PLUGIN_coin_WriteOwnCodeWord(
            (u32)&PLUGIN_coin_newslistIconBaseWord,
            iconBase + (2u * sizeof(u32))
        );
    }
}
