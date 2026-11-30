#define main ExistingGatewayFixtureMain
#define uart_m_transport_send fixture_unused_send
#define uart_m_transport_send_context fixture_unused_send_context
#define uart_m_transport_invalidate_context fixture_unused_invalidate_context
#include "test_gateway_adapter.c"
#undef main
#undef uart_m_transport_send
#undef uart_m_transport_send_context
#undef uart_m_transport_invalidate_context
#include "wire_io.h"
static gateway_adapter_t *sil_adapter;
static uart_m_transport_t *sil_transport;
static uart_m_transport_engine_t sil_receiver;
static uint32_t sil_generation, last_observation, last_app;
static unsigned last_context_write;
static FILE *ble_file;
static SilRow current_row;
static bool sil_receive(const uart_m_transport_rx_message_t *m,void *unused)
{
    unsigned before=s_vehicle_notify_calls;
    (void)unused;
    gateway_adapter_on_uart_message(m,sil_adapter);
    CHECK(gateway_adapter_host_process_one(sil_adapter,current_row.at));
    if(s_vehicle_notify_calls>before){
        SilRow row=current_row;row.id=s_vehicle_type;row.len=s_vehicle_payload_length;
        row.fd=row.brs=row.dlc=0U;memcpy(row.bytes,s_vehicle_payload,row.len);sil_write(ble_file,&row);
    }
    return true;
}
int SilEspStart(const char *path)
{
    uart_m_transport_config_t c={0};gateway_monitor_context_tx_policy_t p={0};gateway_core_context_t context;
    sil_adapter=start_adapter_with_registration(8U,0x70U);CHECK(sil_adapter!=NULL);
    CHECK(establish_monitor_context(sil_adapter,true,&sil_generation,&context));
    gateway_adapter_host_enable_monitor_observation(sil_adapter);
    c.uart_port=2;c.tx_gpio=27;c.rx_gpio=26;c.rts_gpio=c.cts_gpio=-1;c.baud_rate=115200U;
    c.data_bits=8U;c.stop_bits=UART_M_TRANSPORT_STOP_BITS_1;
    c.driver_rx_buffer_size=c.driver_tx_buffer_size=512U;c.driver_event_queue_depth=8U;
    c.tx_queue_depth=2U;c.rx_delivery_queue_depth=3U;c.rx_chunk_size=64U;
    c.uart_event_wait_ms=10U;c.frame_assembly_timeout_ms=50U;c.tx_complete_timeout_ms=c.shutdown_timeout_ms=100U;
    c.rx_task_stack_size=c.tx_task_stack_size=c.dispatch_task_stack_size=2048U;
    c.rx_task_priority=c.tx_task_priority=5U;c.dispatch_task_priority=4U;c.first_tx_sequence=1U;
    CHECK(uart_m_transport_init(&sil_transport,&c,gateway_adapter_on_uart_message,sil_adapter)==UART_M_TRANSPORT_OK);
    p.approved=true;p.refresh_period_ms=200U;p.queued_context_ttl_ms=600U;
    p.sources.registration_connection_ttl_ms=600U;p.sources.app_ttl_ms=1000U;
    CHECK(gateway_adapter_bind_monitor_context_tx(sil_adapter,sil_transport,&p)==ESP_OK);
    CHECK(gateway_adapter_host_process_one(sil_adapter,7U));
    CHECK(uart_m_transport_engine_init(&sil_receiver,1U,sil_receive,NULL)==UART_M_TRANSPORT_OK);
    ble_file=fopen(path,"w");CHECK(ble_file!=NULL);return 1;
}
/* Real APP_STATE event processing and P6 fixture; real UART queue/AGE/codec.
 * Only GPIO/RTOS/driver/bonding storage are existing Host mocks. */
int SilEspContext(uint32_t now,uint8_t *bytes,size_t *length)
{
    ble_gatt_server_event_t event;
    mock_idf_set_time_ms(now);
    if(last_app==0U || now-last_app>=500U){
        event=ble_event(BLE_GATT_EVENT_APP_STATE,70U,sil_generation);
        event.data.app_state.app_instance_id=1U;event.data.app_state.active=true;
        CHECK(process_ble_event(sil_adapter,&event,now));last_app=now;
    }
    if(last_observation==0U || now-last_observation>=200U){
        event=peer_observation(sil_generation,now);
        CHECK(process_ble_event(sil_adapter,&event,now));last_observation=now;
        CHECK(mock_idf_run_task(3U));
    }
    *length=0U;
    if(mock_idf_uart_write_count()!=last_context_write){
        last_context_write=mock_idf_uart_write_count();
        *length=mock_idf_last_uart_write(bytes,UART_M_MAX_FRAME_SIZE);
    }
    CHECK(s_status[3]==0U && P6_PRODUCTION_BINDING_ENABLED==0 && GATEWAY_CORE_PRODUCTION_ROUTING_ENABLED==0);
    return 1;
}
int SilEspDownlink(const SilRow *row)
{
    uart_m_transport_feed_result_t result;
    current_row=*row;mock_idf_set_time_ms(row->at);
    CHECK(uart_m_transport_engine_feed(&sil_receiver,row->bytes,row->len/2U,(int64_t)row->at*1000,&result)==UART_M_TRANSPORT_OK);
    CHECK(uart_m_transport_engine_feed(&sil_receiver,row->bytes+row->len/2U,row->len-row->len/2U,(int64_t)row->at*1000,&result)==UART_M_TRANSPORT_OK);
    return 1;
}
int SilEspStop(void)
{
    printf("ESP actual parser/Gateway: BLE payloads=%u, M_CONTEXT UART driver submissions=%u; SessionReady=0\n",s_vehicle_notify_calls,last_context_write);
    fclose(ble_file);CHECK(gateway_adapter_stop(&sil_adapter)==ESP_OK);
    CHECK(uart_m_transport_deinit(&sil_transport)==UART_M_TRANSPORT_OK);return 1;
}
