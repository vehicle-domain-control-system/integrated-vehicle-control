#define main ExistingVssFixtureMain
#define __wrap_VssApp_OnDomainWarningState FixtureWrapWarning
#include "test_vss_integ.c"
#undef main
#undef __wrap_VssApp_OnDomainWarningState
#include "wire_io.h"
extern void SilVssStatusOpen(const char *);
extern void SilVssStatusClose(void);
extern int SilVssInject(const SilRow *);
static NetVssWarningState delivered_warning;
void __wrap_VssApp_OnDomainWarningState(const NetVssWarningState *m,const NetCanRxMeta *meta)
{delivered_warning=*m;FixtureWrapWarning(m,meta);}
int main(int argc,char **argv)
{
    SilRow row;FILE *input;unsigned frames=0U,caution=0U,emergency=0U,invalid=0U,stale=0U;unsigned covered=0U;
    uint64_t receiver_origin;unsigned producer_origin=0U;
    CHECK(argc==3);s_case="additional_vss";input=fopen(argv[1],"r");CHECK(input!=NULL);
    SilVssStatusOpen(argv[2]);CHECK(Boot());CHECK(!s_dom.warnings);
    receiver_origin=NowMs();
    while(sil_read(input,&row)==1){
        if(row.id!=0x0C0U && row.id!=0x160U)continue;
        if(frames==0U){producer_origin=row.at;printf("VSS clock mapping: Domain first TX=%u -> VSS boot-complete RX=%llu, subsequent inter-frame deltas preserved\n",producer_origin,(unsigned long long)receiver_origin);}
        while(NowMs()<receiver_origin+(row.at-producer_origin))Step();
        CHECK(SilVssInject(&row));Loop();++frames;
        View();
        if(Playing(VSS_SIGNAL_REAR_RISK,VSS_VALUE_CAUTION))++caution;
        if(Playing(VSS_SIGNAL_REAR_RISK,VSS_VALUE_EMERGENCY))++emergency;
        if(delivered_warning.rear_obstacle_quality==NET_QUALITY_INVALID)++invalid;
        if(delivered_warning.rear_obstacle_quality==NET_QUALITY_STALE)++stale;
        if(strcmp(row.label,"normal")==0&&delivered_warning.rear_obstacle_state==0U&&!s_view.present)covered|=1U;
        if(strcmp(row.label,"caution")==0&&Playing(VSS_SIGNAL_REAR_RISK,VSS_VALUE_CAUTION))covered|=2U;
        if(strcmp(row.label,"emergency")==0&&Playing(VSS_SIGNAL_REAR_RISK,VSS_VALUE_EMERGENCY))covered|=4U;
        if(strcmp(row.label,"downgrade")==0&&Playing(VSS_SIGNAL_REAR_RISK,VSS_VALUE_CAUTION))covered|=8U;
        if(strcmp(row.label,"clear")==0&&delivered_warning.rear_obstacle_state==0U&&!s_view.present)covered|=16U;
        if(strcmp(row.label,"no_object")==0&&delivered_warning.rear_obstacle_state==0U&&delivered_warning.rear_obstacle_quality==0U)covered|=32U;
        if(strcmp(row.label,"invalid")==0&&delivered_warning.rear_obstacle_quality!=0U)covered|=64U;
        if(strcmp(row.label,"no_echo")==0&&delivered_warning.rear_obstacle_quality!=0U)covered|=128U;
        if(strcmp(row.label,"recover")==0&&Playing(VSS_SIGNAL_REAR_RISK,VSS_VALUE_CAUTION))covered|=256U;
        if(strcmp(row.label,"restored")==0&&Playing(VSS_SIGNAL_REAR_RISK,VSS_VALUE_CAUTION))covered|=512U;
        printf("VSS %s t=%u frame=%X rear=%u quality=%u age=%u playback_present=%u signal=%u value=%u stop=%u\n",row.label,row.at,row.id,delivered_warning.rear_obstacle_state,delivered_warning.rear_obstacle_quality,delivered_warning.rear_obstacle_original_age_ms,s_view.present,(unsigned)s_view.candidate.signal,(unsigned)s_view.candidate.value,s_view.stopRequested);
    }
    CHECK(frames>0U);RunMs(3000U);View();
    printf("VSS bounded warning-loss result: idle=%u adoptions=%u cautions=%u emergencies=%u invalid=%u stale=%u audio_start_calls=%u audio_stops=%u\n",!s_view.present,s_flow.adoptions,caution,emergency,invalid,stale,HalMock_AudioStartCalls(),HalMock_AudioStops());
    printf("VSS actual stage scenario coverage mask=%u (required=1023)\n",covered);
    CHECK(!s_view.present);CHECK(caution>0U && emergency>0U);CHECK(covered==1023U);
    CHECK(Invariants()==0);
    HalMock_SaiError();RunMs(1500U);View();
    printf("VSS physical output fault injection: AudioTx fault_mask=%u health status_published=%u\n",(unsigned)AudioTx_FaultMask(),s_flow.statusPublished);
    CHECK(AudioTx_FaultMask()!=0U);SilVssStatusClose();fclose(input);return 0;
}
