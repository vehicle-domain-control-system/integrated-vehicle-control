/* Existing RTD/bus fixture; only its replacement application callbacks are
 * renamed. The linked CIS application supplies the actual callbacks. */
#define main ExistingCisFixtureMain
#define CisApp_OnDomainPermission FixturePermission
#define CisApp_OnPiVisionResult FixtureVisionResult
#define CisApp_OnPiVisionStatus FixtureVisionStatus
#include "test_cis_node_e2e.c"
#undef main
#undef CisApp_OnDomainPermission
#undef CisApp_OnPiVisionResult
#undef CisApp_OnPiVisionStatus
#include "cis_app.h"
#include "cis_net_adapter.h"
#include "hcsr04.h"
#include "dht22.h"
#include "veml7700.h"
#include "wire_io.h"
static unsigned sample_mode;
static uint32_t echo_us;
static uint32_t last_env;
/* Only the physical sensor driver is replaced; classification/quality remain
 * rear_logic/env_logic/lux_logic and vision_logic product implementations. */
void hcsr04_init(void) {}
bool hcsr04_idle(void) { return true; }
bool hcsr04_step(rear_state_t *s,uint32_t t)
{
    if(sample_mode==0U || t%80U!=0U) return false;
    if(sample_mode==2U) rear_on_no_echo(s,t); else rear_on_echo(s,echo_us,t);
    return true;
}
void dht22_init(void) {}
bool dht22_step(env_state_t *s,uint32_t t,bool allowed)
{
    if(!allowed || sample_mode==0U || (last_env!=0U && t-last_env<2000U)) return false;
    last_env=t;
    if(sample_mode==3U) env_on_failure(s,t); else env_on_reading(s,235,550,t);
    return true;
}
bool veml7700_init(void) { return true; }
bool veml7700_step(lux_state_t *s,uint32_t t,bool allowed)
{
    if(!allowed || sample_mode==0U || t%200U!=0U) return false;
    lux_on_raw(s,sample_mode==3U?UINT16_MAX:650U,t); return true;
}
static const char *label_at(unsigned t)
{
    if(t<200U)return "initial_no_data";
    if(t<600U)return "normal";
    if(t<1000U)return "caution";
    if(t<1400U)return "emergency";
    if(t<1800U)return "downgrade";
    if(t<2200U)return "clear";
    if(t<2600U)return "no_object";
    if(t<3000U)return "invalid";
    if(t<3400U)return "no_echo";
    if(t<4000U)return "recover";
    if(t<4800U)return "disconnected";
    return "restored";
}
int main(int argc,char **argv)
{
    FILE *out; unsigned t, consumed=0U; uint16_t link=1U; uint32_t vision=0U;
    CHECK(argc==2); out=fopen(argv[1],"w"); CHECK(out!=NULL);
    case_name="additional_cis"; reset_bench(); cis_app_init(); cis_net_adapter_init();
    CHECK(diag().stage==NET_NODE_STAGE_READY);
    for(t=0U;t<=5400U;++t){
        const char *label=label_at(t);
        sample_mode=t<200U?0U:(t>=3000U&&t<3400U?2U:1U);
        echo_us=t<600U?5800U:t<1000U?3480U:t<1400U?1740U:t<1800U?3480U:t<2200U?5800U:t<2600U?38000U:t<3000U?100U:3480U;
        if(t>=200U && t%200U==0U){
            NetUpperUartMessage m=vision_message(link++,++vision,0U); uint64_t at;
            if(t>=2200U&&t<2600U){m.data.p_vision_result.occupant_presence=0U;m.data.p_vision_result.occupant_count=0U;}
            CHECK(line_send(&m,&at)==0); /* actual UART-C decode -> CIS vision */
        }
        cis_app_run((uint32_t)now_ms()); cis_net_adapter_run((uint32_t)now_ms());
        step_ms(1U);
        while(consumed<can_n){
            const CanOut *c=&can_out[consumed++]; SilRow r={0};
            CHECK(consumed<=512U);
            /* This gap is a disconnected physical CAN hop, not changed CIS data. */
            if(t>=4000U&&t<4800U) continue;
            strcpy(r.label,label);r.at=(unsigned)c->at;r.id=c->f.id;r.fd=c->f.fd;r.brs=c->f.brs;r.dlc=c->f.dlc;r.len=c->f.length;
            memcpy(r.bytes,c->f.data,r.len);sil_write(out,&r);
        }
    }
    CHECK(cis_app_rear()->value.valid); CHECK(cis_app_vision()->count.value==2);
    printf("CIS actual app/logic/adapter -> RTD mock CAN: %u frames, boot=%X; physical CAN gap 4000..4800 scenario ticks\n",consumed,NODE_BOOT);
    fclose(out);return 0;
}
