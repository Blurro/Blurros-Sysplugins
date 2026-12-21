#include <3ds.h>
#include "process_patches.h"
#include "csvc.h"

#define PLUGIN_CODE(id)   __attribute__((section(".plugin_" #id), used))
#define PLUGIN_RODATA(id) __attribute__((section(".pluginrodata_" #id), used))
#define PLUGIN_DATA(id)   __attribute__((section(".plugindata_" #id), used))
#define PLUGIN_BSS(id)    __attribute__((section(".pluginbss_" #id), used))

extern void *pluginTable_coin[];
extern u16 g_coinDat;
extern u32 g_coinData[4];
extern u16 g_coinChange[4];
extern u32 g_coinProgressiveEarnedThisCalc;
extern u32 g_coinCalculationValidity;
extern u32 g_coinInvalidBasePending;
extern volatile u32 g_coinHistoryQueryTime[2];
extern volatile u32 g_coinProgressiveFloorActive;
extern u32 g_coinOffset;
extern u16 g_coinEarnedAppliedCounter;
extern const char g_coinMenuProcessName[];

typedef struct
{
    u32 valid;
    u32 liveTotal;
    u32 liveBoundary;
    u32 historyBoundary;
    u32 historyTotal;
    u32 coinsToday;
} CoinStepDiagnostics;

extern volatile CoinStepDiagnostics PLUGIN_coin_stepDiagnostics;

#define COIN_HOST__svcConvertVAToPA ((u32(*)(const void*,bool))pluginTable_coin[10])
#define COIN_HOST__svcFlushEntireDataCache ((void(*)(void))pluginTable_coin[11])
#define COIN_HOST__svcInvalidateEntireInstructionCache ((void(*)(void))pluginTable_coin[12])
#define COIN_HOST__svcCloseHandle ((Result(*)(Handle))pluginTable_coin[23])
#define COIN_HOST__svcWaitSynchronization ((Result(*)(Handle,s64))pluginTable_coin[41])


PLUGIN_DATA(coin) static volatile u32 *g_coinHandoffControl = NULL;
PLUGIN_BSS(coin) static u32 g_coinBootEpoch;


#define COIN_BOOT_EPOCH 54
#define COIN_BOOT_SEALED 55
#define COIN_BOOT_RELEASED 56
#define COIN_BOOT_READY 57
#define COIN_BOOT_ALIAS_DAT 58
#define COIN_BOOT_ALIAS_DATA 59
#define COIN_BOOT_ALIAS_CHANGE 60
#define COIN_HOME_PID 61
#define COIN_NATIVE_BUSY 62
#define COIN_ROS_WRITER 63

#define COIN_REQ 64
#define COIN_GRANT 65
#define COIN_QUARANTINE 66
#define COIN_DELEGATE 67
#define COIN_SEAL_OWNER 68
#define COIN_PRESENTED 71
#define COIN_ABI_WORD 72
#define COIN_WORDS 74u
#define COIN_BOOT_ABI 0x34564F43u

#define HOST_INFO ((Result(*)(s64*,Handle,u32))pluginTable_coin[59])
#define HOST_MAP ((Result(*)(Handle,u32,Handle,u32,u32,MapExFlags))pluginTable_coin[60])
#define HOST_UNMAP ((Result(*)(Handle,u32,u32))pluginTable_coin[61])

extern bool PLUGIN_coin_OpenLiveHome(u32 pid,Handle *home);
extern u32 PLUGIN_coin_ColdHomePid(void);
typedef struct CoinHomeProof { u32 dat,bin,change,control,launch; } CoinHomeProof;


PLUGIN_CODE(coin) static bool PLUGIN_coin_StartupGateOwned(
    const volatile u32 *control, u32 epoch)
{
    if (!control || !epoch)
        return false;
    const u32 id=control[COIN_REQ];
    __dmb();
    return id && !control[COIN_QUARANTINE] && id==control[COIN_GRANT] &&
        id==control[COIN_PRESENTED] && control[COIN_SEAL_OWNER] &&
        control[COIN_BOOT_EPOCH] == epoch && control[COIN_BOOT_SEALED] == epoch &&
        !control[COIN_BOOT_RELEASED] && !control[0] && control[COIN_REQ]==id;
}

PLUGIN_CODE(coin) u32 PLUGIN_coin_HomeEpoch(void)
{
    return g_coinHandoffControl && g_coinHandoffControl[COIN_BOOT_EPOCH] == g_coinBootEpoch
        ? g_coinBootEpoch : 0;
}

PLUGIN_CODE(coin) bool PLUGIN_coin_StartupOwnsHome(void)
{
    return PLUGIN_coin_StartupGateOwned(g_coinHandoffControl, g_coinBootEpoch);
}

PLUGIN_CODE(coin) bool PLUGIN_coin_StartupNativeReady(void)
{
    return PLUGIN_coin_StartupOwnsHome() && g_coinHandoffControl[COIN_HOME_PID] != 0;
}

// mark accounting ready without pausing HOME
PLUGIN_CODE(coin) void PLUGIN_coin_PublishAccountingReady(void)
{
    if (g_coinHandoffControl)
    {
        g_coinHandoffControl[7] = 1u;
        COIN_HOST__svcFlushEntireDataCache();
    }
}

PLUGIN_CODE(coin) bool PLUGIN_coin_HomeAccountingReady(void)
{
    return g_coinHandoffControl && g_coinHandoffControl[7] == 1u;
}

// prepared private values can be read before the first successful full save
PLUGIN_CODE(coin) bool PLUGIN_coin_HomeAccountingPrepared(void)
{
    return g_coinHandoffControl &&
        (g_coinHandoffControl[7] == 1u || g_coinHandoffControl[7] == 2u);
}

PLUGIN_CODE(coin) bool PLUGIN_coin_SettingsRequestPending(void)
{
    return g_coinHandoffControl && g_coinHandoffControl[14] == 1u;
}

// only call these with HOME locked at a coin boundary
PLUGIN_CODE(coin) bool PLUGIN_coin_CopySettingsRequest(u32 out[4])
{
    if (!out || !PLUGIN_coin_SettingsRequestPending())
        return false;
    for (u32 i = 0; i < 4u; i++)
        out[i] = g_coinHandoffControl[15u + i];
    return true;
}

PLUGIN_CODE(coin) void PLUGIN_coin_FinishSettingsRequest(
    const u32 accounting[5], bool saved, u32 *generation
)
{
    if (!g_coinHandoffControl || g_coinHandoffControl[14] != 1u)
        return;
    if (saved && accounting && accounting[0] == 1u)
    {
        for (u32 i = 1u; i < 5u; i++)
            g_coinHandoffControl[7u + i] = accounting[i];
        g_coinHandoffControl[13] = 0;
        g_coinHandoffControl[12]++;
        if (generation)
            *generation = g_coinHandoffControl[12];
    }
    COIN_HOST__svcFlushEntireDataCache();
    g_coinHandoffControl[14] = saved ? 2u : 3u;
    COIN_HOST__svcFlushEntireDataCache();
}

PLUGIN_CODE(coin) bool PLUGIN_coin_CopyHomeAccounting(u32 out[5], u32 *generation)
{
    if (!PLUGIN_coin_HomeAccountingPrepared())
        return false;
    out[0] = 1u;
    for (u32 i = 1u; i < 5u; i++)
        out[i] = g_coinHandoffControl[7u + i];
    *generation = g_coinHandoffControl[12];
    return true;
}

PLUGIN_CODE(coin) bool PLUGIN_coin_HomeAccountingChanged(u32 savedGeneration)
{
    return g_coinHandoffControl && g_coinHandoffControl[7] == 1u &&
        g_coinHandoffControl[12] != savedGeneration;
}

PLUGIN_CODE(coin) u32 PLUGIN_coin_HomeCatchupState(void)
{
    return g_coinHandoffControl ? g_coinHandoffControl[24] : 0u;
}

// HOME's RTC gate runs before catch-up, so only trust the completed calc stamp
PLUGIN_CODE(coin) bool PLUGIN_coin_HomeFinishedDay(u32 stamp)
{
    return stamp && g_coinHandoffControl &&
        g_coinHandoffControl[53] == stamp;
}

PLUGIN_CODE(coin) bool PLUGIN_coin_CopyHomeCatchup(u32 out[5])
{
    // the completed event stays pending through later HOME saves
    if (!g_coinHandoffControl || !out || g_coinHandoffControl[24] != 4u ||
        (s32)(g_coinHandoffControl[12] -
            (g_coinHandoffControl[34] + 1u)) < 0)
        return false;
    out[0] = g_coinHandoffControl[27];
    out[1] = g_coinHandoffControl[28];
    out[2] = g_coinHandoffControl[31];
    out[3] = g_coinHandoffControl[33];
    out[4] = g_coinHandoffControl[34] + 1u;
    return true;
}

PLUGIN_CODE(coin) bool PLUGIN_coin_SetHomeFlatMode(bool flat)
{
    if (!g_coinHandoffControl)
        return false;
    bool oldFlat = (g_coinHandoffControl[19] & 0x40000000u) != 0u;
    if (oldFlat == flat)
        return false;
    g_coinHandoffControl[19] = flat ? 0x40000000u : 0u;
    __dmb();
    return true;
}

PLUGIN_CODE(coin) void PLUGIN_coin_PublishSavedExtension(
    u32 generation, u32 todayWord, u32 dayState)
{
    if (!g_coinHandoffControl || g_coinHandoffControl[12] != generation)
        return;
    g_coinHandoffControl[19] =
        ((todayWord & 0x40000000u) ? 0x40000000u : 0u) |
        ((todayWord >> 16) & 0x3FFFu);
    g_coinHandoffControl[23] = dayState;
    __dmb();
}

PLUGIN_CODE(coin) static u32 PLUGIN_coin_Phys(const void *pointer)
{
    return COIN_HOST__svcConvertVAToPA(pointer, false) | 0x80000000u;
}


// check what the saved offset points to before trusting any pointers
PLUGIN_CODE(coin) static bool PLUGIN_coin_Descriptor(const volatile u32 *p,CoinHomeProof *view)
{
    const u32 dat=p[0], bin=p[1], change=p[2], control=p[9], id=p[10];
    if (!(dat>=0x80001000u && dat<=0xaffff000u) || (dat&0xfffu) ||
        bin!=dat+4u || change!=dat+20u || control!=dat+0x5cu ||
        (control&0xfffu)+COIN_WORDS*sizeof(u32)>0x1000u ||
        p[3]!=0x0061004du || p[4]!=0x00650078u || p[5]!=100u ||
        p[6]!=0xe51ff004u || p[8]!=0xea000001u || !id)
        return false;
    volatile u32 *s=(volatile u32*)control;
    if (s[COIN_ABI_WORD]!=COIN_BOOT_ABI)
        return false;
    view->dat=dat;
    view->bin=bin;
    view->change=change;
    view->control=control;
    view->launch=id;
    return true;
}

// drop the HOME mapping and handle here, before any SD or PTM work
PLUGIN_CODE(coin) static bool PLUGIN_coin_ReadHome(u32 pid,CoinHomeProof *view,bool *incompatible)
{
    Handle h=0;
    if (!PLUGIN_coin_OpenLiveHome(pid,&h))
        return false;
    bool valid=false;
    const u32 offset=g_coinOffset;
    s64 text=0,base=0;
    if (offset>=0x100000u && offset<=0x7fffffd4u && !(offset&3u) &&
        R_SUCCEEDED(HOST_INFO(&text,h,0x10002u)) &&
        R_SUCCEEDED(HOST_INFO(&base,h,0x10005u)) &&
        base==0x100000 && text>=0 && text<=0x7fe00000 &&
        (u32)text>=44u && offset-0x100000u <= (u32)text-44u)
    {
        u32 inPage=offset&0xfffu;
        const u32 mapSize=inPage+44u > 0x1000u ? 0x2000u : 0x1000u;
        if (R_SUCCEEDED(HOST_MAP(CUR_PROCESS_HANDLE,0x100000u,h,offset&~0xfffu,mapSize,0)))
        {
            bool framed=PLUGIN_coin_Descriptor((const volatile u32*)(0x100000u+inPage),view);
            bool unmapped=R_SUCCEEDED(HOST_UNMAP(CUR_PROCESS_HANDLE,0x100000u,mapSize));
            bool live=R_DESCRIPTION(COIN_HOST__svcWaitSynchronization(h,0))==RD_TIMEOUT;
            valid=framed&&unmapped&&live;
            if (incompatible&&!framed&&unmapped&&live)
                *incompatible=true;
        }
    }
    if (R_FAILED(COIN_HOST__svcCloseHandle(h)))
        return false;
    return valid;
}

PLUGIN_CODE(coin) static bool PLUGIN_coin_SameRequest(const volatile u32 *s,u32 id,u32 pid,u32 grant)
{
    const u32 first=s[COIN_REQ];
    __dmb();
    if (!first || first!=id || s[COIN_HOME_PID]!=pid || s[COIN_GRANT]!=grant ||
        s[COIN_QUARANTINE])
        return false;
    __dmb();
    return s[COIN_REQ]==first;
}

PLUGIN_CODE(coin) static bool PLUGIN_coin_LiveRequest(const volatile u32 *s,u32 id,u32 pid,u32 grant)
{
    CoinHomeProof proof;
    return pid && PLUGIN_coin_SameRequest(s,id,pid,grant) &&
        PLUGIN_coin_ReadHome(pid,&proof,NULL) && proof.launch==id &&
        proof.control==(u32)s && PLUGIN_coin_SameRequest(s,id,pid,grant);
}

PLUGIN_CODE(coin) static bool PLUGIN_coin_Drained(const volatile u32 *s)
{
    const u32 busy=s[COIN_NATIVE_BUSY];
    __dmb();
    return !busy && !s[0] && s[24]!=3u;
}

// Rosalina holds the Coin lock and is the only one granting launches now
PLUGIN_CODE(coin) static void PLUGIN_coin_DelegateGrant(volatile u32 *s,u32 id,u32 old)
{
    if (!id || !s[COIN_DELEGATE] || s[COIN_ROS_WRITER] || !PLUGIN_coin_Drained(s))
        return;
    __dmb();
    u32 pid=s[COIN_HOME_PID];
    if (!PLUGIN_coin_LiveRequest(s,id,pid,old) || !PLUGIN_coin_Drained(s) ||
        !PLUGIN_coin_SameRequest(s,id,pid,old))
        return;
    s[COIN_GRANT]=id; // grant the launch we checked, not whatever came in since
    __dmb();
}

PLUGIN_CODE(coin) void PLUGIN_coin_ReconcileHome(void)
{
    volatile u32 *s=g_coinHandoffControl;
    if (s)
    {
        u32 id=s[COIN_REQ], old=s[COIN_GRANT];
        if (id!=old)
            PLUGIN_coin_DelegateGrant(s,id,old);
    }
}

PLUGIN_CODE(coin) static void PLUGIN_coin_DropWriter(volatile u32 *s)
{
    COIN_HOST__svcFlushEntireDataCache();
    __dmb();
    s[COIN_ROS_WRITER]=0;
    __dmb();
}

PLUGIN_CODE(coin) static bool PLUGIN_coin_TryWriter(volatile u32 *s,u32 id,u32 pid)
{
    if (!id || s[COIN_ROS_WRITER] ||
        !PLUGIN_coin_LiveRequest(s,id,pid,id))
        return false;
    s[COIN_ROS_WRITER]=id;
    __dmb();
    if (!PLUGIN_coin_Drained(s) || !PLUGIN_coin_SameRequest(s,id,pid,id))
    {
        PLUGIN_coin_DropWriter(s);
        return false;
    }
    return true;
}

PLUGIN_CODE(coin) bool PLUGIN_coin_HomeWriteCurrent(Handle lease)
{
    volatile u32 *s=g_coinHandoffControl;
    return s && lease && s[COIN_ROS_WRITER]==lease &&
        PLUGIN_coin_LiveRequest(s,lease,s[COIN_HOME_PID],lease);
}

PLUGIN_CODE(coin) bool PLUGIN_coin_AttachHomeMenu(bool *incompatible)
{
    if (incompatible)
        *incompatible=false;
    if (g_coinHandoffControl)
    {
        // already copied the wallet pointers, just check which HOME can use them
        PLUGIN_coin_ReconcileHome();
        return true;
    }
    CoinHomeProof proof;
    const u32 pid=PLUGIN_coin_ColdHomePid();
    if (!PLUGIN_coin_ReadHome(pid,&proof,incompatible))
        return false;
    volatile u32 *handoffControl=(volatile u32*)proof.control;
    const u32 id=proof.launch;
    const u32 old=handoffControl[COIN_GRANT];
    if (!PLUGIN_coin_SameRequest(handoffControl,id,pid,old))
        return false;
    if (id!=old)
        PLUGIN_coin_DelegateGrant(handoffControl,id,old);
    const u32 epoch=handoffControl[COIN_BOOT_EPOCH];
    if (!PLUGIN_coin_StartupGateOwned(handoffControl,epoch) ||
        handoffControl[COIN_BOOT_ALIAS_DAT] != proof.dat ||
        handoffControl[COIN_BOOT_ALIAS_DATA] != proof.bin ||
        handoffControl[COIN_BOOT_ALIAS_CHANGE] != proof.change ||
        !PLUGIN_coin_TryWriter(handoffControl,id,pid))
        return false;
    u16 *loaderDat=(u16*)proof.dat;
    u32 *loaderData=(u32*)proof.bin;
    u16 *loaderChange=(u16*)proof.change;

    g_coinDat = *loaderDat;
    g_coinData[0] = loaderData[0];
    g_coinData[1] = loaderData[1];
    g_coinData[2] = loaderData[2];
    g_coinData[3] = loaderData[3];
    g_coinChange[0] = loaderChange[0];
    g_coinEarnedAppliedCounter = 0;
    g_coinChange[1] = 0;
    g_coinChange[2] = 0;
    g_coinProgressiveEarnedThisCalc = 0;
    g_coinCalculationValidity = 0;
    g_coinInvalidBasePending = (loaderChange[1] & 0x8000u) != 0;

    volatile u32 *loaderDiagnostics = (volatile u32*)((u8*)loaderChange + 8);
    PLUGIN_coin_stepDiagnostics.valid = loaderDiagnostics[0];
    PLUGIN_coin_stepDiagnostics.liveTotal = loaderDiagnostics[1];
    PLUGIN_coin_stepDiagnostics.liveBoundary = loaderDiagnostics[2];
    PLUGIN_coin_stepDiagnostics.historyBoundary = loaderDiagnostics[3];
    PLUGIN_coin_stepDiagnostics.historyTotal = loaderDiagnostics[4];
    PLUGIN_coin_stepDiagnostics.coinsToday = loaderDiagnostics[5];
    g_coinHistoryQueryTime[0] = loaderDiagnostics[13];
    g_coinHistoryQueryTime[1] = loaderDiagnostics[14];
    g_coinProgressiveFloorActive = loaderDiagnostics[15];

    handoffControl[COIN_BOOT_ALIAS_DAT] = PLUGIN_coin_Phys(&g_coinDat);
    handoffControl[COIN_BOOT_ALIAS_DATA] = PLUGIN_coin_Phys(g_coinData);
    handoffControl[COIN_BOOT_ALIAS_CHANGE] = PLUGIN_coin_Phys(g_coinChange);
    g_coinBootEpoch = epoch;
    g_coinHandoffControl = handoffControl;
    PLUGIN_coin_DropWriter(handoffControl);

    return true;
}

PLUGIN_CODE(coin) u32 PLUGIN_coin_RtcDayDecision(void)
{
    if (!g_coinHandoffControl)
        return 0;

    __dmb();
    return g_coinHandoffControl[2];
}

PLUGIN_CODE(coin) bool PLUGIN_coin_RtcDayDecisionPending(void)
{
    return PLUGIN_coin_RtcDayDecision() != 0u;
}

PLUGIN_CODE(coin) bool PLUGIN_coin_RtcExactNextDayPending(void)
{
    return PLUGIN_coin_RtcDayDecision() == 1u;
}

PLUGIN_CODE(coin) u32 PLUGIN_coin_RtcPreviousProgressiveRemainder(void)
{
    if (!g_coinHandoffControl || PLUGIN_coin_RtcDayDecision() != 1u)
        return 0;

    __dmb();
    return g_coinHandoffControl[3];
}

PLUGIN_CODE(coin) u32 PLUGIN_coin_RtcPreviousCoinsToday(void)
{
    if (!g_coinHandoffControl || PLUGIN_coin_RtcDayDecision() != 1u)
        return 0;

    __dmb();
    return g_coinHandoffControl[6];
}

PLUGIN_CODE(coin) u32 PLUGIN_coin_RtcDecisionCalendarStamp(void)
{
    if (!g_coinHandoffControl)
        return 0;

    __dmb();
    return g_coinHandoffControl[4];
}

PLUGIN_CODE(coin) u32 PLUGIN_coin_RtcObservedCalendarStamp(void)
{
    if (!g_coinHandoffControl)
        return 0;

    __dmb();
    return g_coinHandoffControl[5];
}

PLUGIN_CODE(coin) void PLUGIN_coin_ConsumeRtcDayDecision(void)
{
    if (!g_coinHandoffControl)
        return;

    g_coinHandoffControl[2] = 0;
    g_coinHandoffControl[3] = 0;
    g_coinHandoffControl[4] = 0;
    g_coinHandoffControl[6] = 0;
    __dmb();
}

PLUGIN_CODE(coin) bool PLUGIN_coin_LockHomeState(Handle *lease)
{
    volatile u32 *s=g_coinHandoffControl;
    if (!s || !lease)
        return false;
    const u32 id=s[COIN_REQ];
    __dmb();
    if (!PLUGIN_coin_TryWriter(s,id,s[COIN_HOME_PID]))
        return false;
    *lease=id; // this is a launch ID, not a handle to close
    return true;
}

PLUGIN_CODE(coin) bool PLUGIN_coin_UnlockHomeState(Handle lease)
{
    volatile u32 *s=g_coinHandoffControl;
    if (!s || !lease || s[COIN_ROS_WRITER]!=lease)
        return false;
    PLUGIN_coin_DropWriter(s);
    return true;
}

PLUGIN_CODE(coin) bool PLUGIN_coin_ReleaseStartupHome(void)
{
    Handle home = 0;
    if (!PLUGIN_coin_StartupOwnsHome() || !PLUGIN_coin_LockHomeState(&home))
        return false;
    g_coinHandoffControl[COIN_BOOT_RELEASED] = g_coinBootEpoch;
    return PLUGIN_coin_UnlockHomeState(home);
}

PLUGIN_CODE(coin) u32 PLUGIN_coin_EditorWitness(Handle lease,bool deferred)
{
    volatile u32 *s=g_coinHandoffControl;
    if (!s || !lease || s[COIN_ROS_WRITER]!=lease)
        return 0;
    const u32 id=deferred ? s[COIN_REQ] : lease;
    __dmb();
    return PLUGIN_coin_LiveRequest(s,id,s[COIN_HOME_PID],lease) ? id : 0;
}
#define COIN_DISPLAY_COMMITTED 69u

PLUGIN_CODE(coin) static u32 PLUGIN_coin_PackDisplay(u32 native,u32 wallet)
{
    if (native>300u)
        return 0;
    return 0x80000000u|(native<<15)|(wallet>30000u?30000u:wallet);
}

PLUGIN_CODE(coin) static bool PLUGIN_coin_DisplayLease(
    const volatile u32 *s,Handle lease)
{
    return s&&lease&&g_coinBootEpoch&&s[COIN_BOOT_EPOCH]==g_coinBootEpoch&&
        s[COIN_ROS_WRITER]==lease&&s[COIN_GRANT]==lease&&!s[COIN_QUARANTINE];
}

PLUGIN_CODE(coin) bool PLUGIN_coin_PublishCommittedDisplay(Handle lease,u32 native,u32 full)
{
    volatile u32 *s=g_coinHandoffControl;
    const u32 pair=PLUGIN_coin_PackDisplay(native,full);
    if (!pair||!PLUGIN_coin_DisplayLease(s,lease))
        return false;
    s[COIN_DISPLAY_COMMITTED]=pair;
    // the caller makes this visible before letting HOME back in
    return true;
}

PLUGIN_CODE(coin) bool PLUGIN_coin_CommitCatchupReceipt(Handle lease,u32 wallet,u32 generation)
{
    volatile u32 *s=g_coinHandoffControl;
    if (!PLUGIN_coin_DisplayLease(s,lease)||
        s[24]!=4u||s[34]+1u!=generation||(s32)(s[12]-generation)<0)
        return false;
    const u32 before=s[36];
    if (wallet>30000u||before>wallet||s[33]!=wallet-before)
        return false;
    s[COIN_DISPLAY_COMMITTED]=0x80000000u|((wallet>300u?300u:wallet)<<15)|wallet;
    __dmb();
    // a new HOME launch doesn't cancel a receipt from the same boot
    if (s[COIN_QUARANTINE]||s[24]!=4u||s[34]+1u!=generation)
        return false;
    s[24]=0u;
    __dmb();
    return true;
}

PLUGIN_CODE(coin) bool PLUGIN_coin_EditorCommit(Handle lease,u32 witness,u16 native,u16 dat,u32 wallet)
{
    volatile u32 *s=g_coinHandoffControl;
    const u32 pair=PLUGIN_coin_PackDisplay(native,wallet);
    if (!pair||dat>300u||!PLUGIN_coin_DisplayLease(s,lease)||
        !PLUGIN_coin_SameRequest(s,witness,s[COIN_HOME_PID],lease))
        return false;
    g_coinData[0]=wallet;
    g_coinDat=dat;
    __dmb();
    s[COIN_DISPLAY_COMMITTED]=pair;
    return true;
}
