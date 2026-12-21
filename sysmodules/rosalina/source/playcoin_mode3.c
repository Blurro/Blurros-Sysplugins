#include <stdint.h>
#include <stddef.h>
#define CAP 64
#define CODE __attribute__((section(".plugin_coin"), used))
typedef struct {
 uint32_t hand;
 uint8_t count, known, cool, burst;
 uint64_t hint;
 uint32_t old[CAP];
} Cold;
typedef struct {
 int (*snapshot)(uint32_t *out, unsigned cap);
 int (*candidate)(uint32_t pid);
} Ops;
#include <3ds/os.h>
_Static_assert(offsetof(osSharedConfig_s,cur_menu_tid)==0xa8,"hint offset");
static inline __attribute__((always_inline)) uint32_t fair(uint32_t *p,unsigned n,uint32_t after){
 uint32_t ix=n,best=0;
 for(unsigned i=0;i<n;++i){
  uint32_t score=p[i]-(after+1u);
  if(p[i] && (ix==n || score<best)){best=score;ix=i;}
 }
 return ix;
}
CODE int PLUGIN_coin_ColdTickImpl(Cold *s,const Ops *ops,uint64_t hint){
 if(hint && hint!=s->hint){s->burst=16;s->cool=0;} // the menu title is a hint to check sooner, not proof HOME is running
 s->hint=hint;
 if(s->cool){--s->cool;return 0;}
 s->cool=s->burst?0:1;
 if(s->burst)--s->burst;
 uint32_t p[CAP+1];int count=ops->snapshot(p,CAP+1);
 if(count<0 || count>CAP+1)return 0;
 unsigned n=(unsigned)count;
 unsigned exact=(n<=CAP);
 if(!exact)n=CAP;
 uint32_t pri[2]={0},npri=0;
 if(exact && s->known){ // only compare complete lists when picking new PIDs
  for(unsigned i=0;i<n && npri<2;++i){
   if(!p[i])continue;
   unsigned j;for(j=0;j<s->count && s->old[j]!=p[i];++j){}
   if(j==s->count)pri[npri++]=p[i];
  }
 }
 if(exact){
  for(unsigned i=0;i<n;++i)s->old[i]=p[i];
  s->count=n;s->known=1;
 }
 for(unsigned a=0;a<4;++a){
  unsigned i=n;
  if(a<npri){
   for(i=0;i<n && p[i]!=pri[a];++i){}
  }
  if(i==n) {i=fair(p,n,s->hand);if(i==n)break;s->hand=p[i];}
  uint32_t pid=p[i];p[i]=0;
  if(ops->candidate(pid))return 1;
 }
 return 0;
}

#include <3ds.h>
extern void *pluginTable_coin[];
#define PCZ_FSGETLIST ((Result(*)(s32*,u32*,s32))pluginTable_coin[57])
#define PCZ_OPEN ((Result(*)(Handle*,u32))pluginTable_coin[58])
#define PCZ_INFO ((Result(*)(s64*,Handle,u32))pluginTable_coin[59])
#define PCZ_WAIT ((Result(*)(Handle,s64))pluginTable_coin[41])
#define PCZ_CLOSE ((Result(*)(Handle))pluginTable_coin[23])
__attribute__((section(".pluginbss_coin"), used)) static Cold cold;
__attribute__((section(".pluginbss_coin"), used)) static u32 g_coinCandidatePid;
__attribute__((section(".pluginrodata_coin"), used)) static const u64 g_coinHomeTids[] = {
    0x0004003000008202ULL, 0x0004003000008f02ULL, 0x0004003000009802ULL,
    0x000400300000a102ULL, 0x000400300000a902ULL, 0x000400300000b102ULL,
};
CODE static int snap(u32 *out,unsigned cap)
{
    s32 count;
    return R_FAILED(PCZ_FSGETLIST(&count,out,(s32)cap)) ? -1 : count;
}

CODE bool PLUGIN_coin_OpenLiveHome(u32 pid,Handle *out)
{
    Handle h=0;
    *out=0;
    if (!pid || R_FAILED(PCZ_OPEN(&h,pid)) || !h)
        return false;
    s64 title=0;
    bool home=false;
    if (R_SUCCEEDED(PCZ_INFO(&title,h,0x10001)))
    {
        for (unsigned i=0;i<sizeof g_coinHomeTids/sizeof *g_coinHomeTids;i++)
            if ((u64)title==g_coinHomeTids[i])
            {
                home=R_DESCRIPTION(PCZ_WAIT(h,0))==RD_TIMEOUT;
                break;
            }
    }
    if (!home)
    {
        (void)PCZ_CLOSE(h);
        return false;
    }
    *out=h;
    return true;
}
CODE static int candidate(u32 pid)
{
    Handle h=0;
    if (!PLUGIN_coin_OpenLiveHome(pid,&h) || R_FAILED(PCZ_CLOSE(h)))
        return 0;
    g_coinCandidatePid=pid;
    return 1;
}
CODE u32 PLUGIN_coin_ColdHomePid(void)
{
    return g_coinCandidatePid;
}
__attribute__((section(".plugindata_coin"), used)) static Ops g_coinColdOps={snap,candidate};
CODE bool PLUGIN_coin_ColdHomeTick(void)
{
    const u32 cached=g_coinCandidatePid;
    if(cached && candidate(cached))
        return true;
    g_coinCandidatePid=0;
    return PLUGIN_coin_ColdTickImpl(&cold,&g_coinColdOps,OS_SharedConfig->cur_menu_tid)!=0;
}
CODE bool PLUGIN_coin_ColdHomeStillLive(void)
{
    const u32 pid=g_coinCandidatePid;
    g_coinCandidatePid=0;
    return pid&&candidate(pid);
}
