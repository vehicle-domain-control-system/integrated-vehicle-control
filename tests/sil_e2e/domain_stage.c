/* Existing fixture supplies clocks, network setup and observation helpers.
 * Its synthetic exchange function is never called by this adapter. */
#include "domain_peer.c"
#include "wire_io.h"
#include "network/net_upper_publish.h"
extern int SilEspStart(const char *);
extern int SilEspContext(uint32_t,uint8_t *,size_t *);
extern int SilEspDownlink(const SilRow *);
extern int SilEspStop(void);
static FILE *warning_file,*uart_file,*context_file;
static const char *scenario="boot";
static NetUpperPublisher sil_publisher;
static NetTxKey pending[32];static NetWireLink pending_link[32];static size_t pending_count;
static unsigned can_sent,uart_sent,vss_stored,vss_blocked;
static NetStatus sil_submit(void *unused,const NetUpperPacket *p,NetTxKey key)
{
    SilRow r={0};(void)unused;
    strcpy(r.label,scenario);r.at=g_provider.nowMs;
    if(pending_count>=32U)return NET_NO_CAPACITY;
    if(p->link==NET_WIRE_CAN){
        r.id=p->can.standard_id;r.fd=p->can.fdf;r.brs=p->can.brs;r.dlc=p->can.dlc;r.len=p->can.length;
        memcpy(r.bytes,p->can.bytes,r.len);sil_write(warning_file,&r);++can_sent;
    }else if(p->link==NET_WIRE_UART_M){
        r.len=p->uart.length;memcpy(r.bytes,p->uart.bytes,r.len);r.id=r.bytes[3];sil_write(uart_file,&r);
        if(!SilEspDownlink(&r))return NET_REJECTED;
        ++uart_sent;
    }else return NET_REJECTED;
    pending_link[pending_count]=p->link;pending[pending_count++]=key;return NET_OK;
}
static const NetUpperPortOps sil_ops={TestClock,sil_submit,TestPoll};
static NetStatus sil_guard(void *unused,const NetUpperPacket *p,NetTxKey key)
{return NetDomainSnapshot_Submit(&sil_ops,unused,p,key,UINT32_C(0x12345678));}
static const NetUpperPortOps sil_guard_ops={TestClock,sil_guard,TestPoll};
static int sil_pass(uint32_t now)
{
    uint8_t bytes[140];size_t length=0U,i;
    g_provider.nowMs=now;
    CHECK(SilEspContext(now,bytes,&length));
    if(length!=0U){
        SilRow r={0};strcpy(r.label,"monitor_context");r.at=now;r.id=1U;r.len=length;memcpy(r.bytes,bytes,length);sil_write(context_file,&r);
        for(i=0;i<length;++i){NetUpperEvent e={0};e.kind=NET_UPPER_UART_BYTE;e.link=NET_WIRE_UART_M;e.capture.port_epoch=TEST_PORT_EPOCH;e.capture.captured_at_ms=now;e.capture.timestamp_known=true;e.byte=bytes[i];CHECK(net_upper_capture(&g_service,&e)==NET_OK);(void)net_upper_step(&g_service,1U);}
    }
    (void)net_domain_c2_step(&g_adapter);
    CHECK(DomainRuntime_Poll(&runtime)==DOMAIN_RUNTIME_OK);
    (void)net_upper_publish_service(&sil_publisher);
    for(i=0;i<NET_UPPER_TX_CAPACITY;++i)(void)net_upper_dispatch(&g_service);
    for(i=0;i<pending_count;++i){NetUpperEvent e={0};e.kind=NET_UPPER_TX_EVENT;
        /* The fake driver reports its local transmission outcome only. */
        e.link=pending_link[i];e.capture.port_epoch=g_service.config.port_epoch[e.link];e.capture.timestamp_known=true;e.capture.captured_at_ms=now;
        e.tx.key=pending[i];e.tx.admission_observed=true;e.tx.accepted=true;e.tx.outcome=NET_TX_SUCCEEDED;e.tx.release_observed=true;
        CHECK(net_upper_capture(&g_service,&e)==NET_OK);
    }
    pending_count=0U;(void)net_upper_step(&g_service,NET_UPPER_POLL_BUDGET);
    return 0;
}
static int sil_start(void)
{
    DomainRuntime_Config_t c={0};NetDomainC2Api api;NetDomainC2Config board;NetDomainC2TransitionBinding transition;
    NetUpperPublishConfig pc={0};
    static const NetUpperPublishEntry entries[]={{NET_WIRE_CAN,0x0C0U,50U,{true,UINT16_MAX+1000U,true}}};
    CHECK(TestStart(false,210U)==0);CHECK(net_domain_c2_unregister(&g_adapter)==NET_OK);
    c.timeProvider=now_read;c.firstCommandId=1U;
    c.cisOccupantStorageEnabled=true;c.cisOccupantPolicy.presenceTtlMs=VSS_WARNING_MANAGER_OCCUPANT_TTL_MS;c.cisOccupantPolicy.countTtlMs=VSS_WARNING_MANAGER_OCCUPANT_TTL_MS;
    /* Keep Production's zero/unapproved status TTLs. No Query/control enable. */
    CHECK(DomainRuntime_Init(&runtime,&c)==DOMAIN_RUNTIME_OK);
    transition=domain_network_transition_binding(&runtime);NetDomainBoard_SetTransitionBinding(&transition);
    CHECK(NetDomainBoard_C2Config(&api,&board));board.domain_boot=UINT32_C(0x12345678);
    pc.can_boot_id=board.domain_boot;pc.entries=entries;pc.entry_count=1U;
    CHECK(net_upper_publish_init(&sil_publisher,&g_service,&pc)==NET_OK);board.publisher=&sil_publisher;
    g_adapter.api=api;g_adapter.config=board;
    CHECK(DomainNetworkAdmissionBridgePrivate_InitMonitoring(&g_bridge,&g_adapter)==DOMAIN_NETWORK_ADMISSION_BRIDGE_PRIVATE_OK);
    CHECK(DomainNetworkAdmissionBridgePrivate_BindApi(&g_bridge,&g_adapter.api)==DOMAIN_NETWORK_ADMISSION_BRIDGE_PRIVATE_OK);
    g_service.config.owner=DomainNetworkAdmissionBridgePrivate_WrapOwner(&g_bridge,net_domain_c2_owner(&g_adapter));
    g_service.config.port.ops=&sil_guard_ops;
    for(size_t i=0;i<NET_UPPER_ROUTE_COUNT;++i){
        const NetWireRegistryEntry *r=net_wire_registry_at(i);size_t index=net_upper_admission_index(i);
        if(r==NULL)continue;
        if(r->link==NET_WIRE_UART_M&&r->id_type==1U)g_service.config.rx_policy[index].maximum_age_ms=2000U+UINT16_MAX;
        /* Same per-field/history choice as Production net_node_domain.c. */
        if(r->link==NET_WIRE_CAN&&(r->id_type==0x300U||r->id_type==0x230U||r->id_type==0x320U||r->id_type==0x340U||r->id_type==0x200U||r->id_type==0x210U||r->id_type==0x220U))g_service.config.rx_per_field_age[index]=true;
    }
    CHECK(net_domain_c2_register(&g_adapter)==NET_OK);return 0;
}
int main(int argc,char **argv)
{
    FILE *in;SilRow row;unsigned count=0U;uint32_t now=210U,base_at=0U;bool selected=false;
    CHECK(argc==7);in=fopen(argv[1],"r");warning_file=fopen(argv[2],"w");uart_file=fopen(argv[3],"w");context_file=fopen(argv[5],"w");
    CHECK(in&&warning_file&&uart_file&&context_file);CHECK(SilEspStart(argv[4]));CHECK(sil_start()==0);
    while(sil_read(in,&row)==1){
        uint32_t target;
        if(strcmp(argv[6],"ALL")!=0 && strcmp(argv[6],"VSS")!=0 && strcmp(row.label,argv[6])!=0)continue;
        if(!selected){base_at=strcmp(argv[6],"ALL")==0||strcmp(argv[6],"VSS")==0?0U:row.at;selected=true;}
        target=row.at-base_at+210U;
        scenario=row.label;
        while(now<target){now=target-now>20U?now+20U:target;CHECK(sil_pass(now)==0);}
        {NetUpperEvent e={0};e.kind=NET_UPPER_CAN_RX;e.link=NET_WIRE_CAN;e.capture.port_epoch=TEST_PORT_EPOCH;e.capture.captured_at_ms=now;e.capture.timestamp_known=true;
        e.can.standard_id=(uint16_t)row.id;e.can.fdf=row.fd!=0U;e.can.brs=row.brs!=0U;e.can.dlc=(uint8_t)row.dlc;e.can.length=row.len;memcpy(e.can.bytes,row.bytes,row.len);
        CHECK(net_upper_capture(&g_service,&e)==NET_OK);(void)net_upper_step(&g_service,1U);}
        CHECK(sil_pass(now)==0);++count;
        if(row.id==0x340U){DomainIf_VssStateReport_t status;
            VehicleStateManager_Slot_t *slot=&runtime.vehicleStateSlots[DOMAIN_RUNTIME_STATE_SLOT_VSS_STATUS];
            const DomainIf_VssStateReport_t *stored=&runtime.vehicleStateStorage.vssStatus;
            CHECK(slot->hasObservation&&slot->hasValue);
            CHECK(slot->sourceGeneration==UINT32_C(0x56535331));
            ++vss_stored;if(DomainIf_QueryGetVssStatus(now,&status)!=DOMAIN_IF_OK)++vss_blocked;
            printf("VSS stored t=%u state=%u availability=%u fault=%u mask=%u last_fault=%u update=%u source_age=%u stored_at=%u; QueryGet blocked\n",now,(unsigned)stored->service.state,(unsigned)stored->service.availability,stored->service.faultActive,stored->faultMask,stored->lastFaultCode,slot->updateSequence,slot->sourceAgeMs,slot->receivedAtMs);
        }
    }
    scenario="ttl_expired";
    for(unsigned i=0;i<60U;++i){now+=20U;CHECK(sil_pass(now)==0);}
    printf("Domain %s: CAN input=%u, actual warning/event CAN=%u, UART=%u, VSS input=%u, status Query blocked=%u (Production TTL unchanged)\n",argv[6],count,can_sent,uart_sent,vss_stored,vss_blocked);
    CHECK(count>0U);CHECK(!runtime.requestCoordinatorEnabled&&!runtime.permissionCoordinatorEnabled&&!runtime.cisOccupantEnabled);
    CHECK(SilEspStop());fclose(in);fclose(warning_file);fclose(uart_file);fclose(context_file);return 0;
}
