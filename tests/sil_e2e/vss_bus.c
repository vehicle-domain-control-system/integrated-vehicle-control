#include <time.h>
/* MinGW lacks C11 timespec_get in this runtime. Only the fixture's optional
 * host duration benchmark uses it; product time remains the HAL tick clock. */
static int SilTimespecGet(struct timespec *out,int base)
{clock_t t=clock();out->tv_sec=t/CLOCKS_PER_SEC;out->tv_nsec=(long)((t%CLOCKS_PER_SEC)*(1000000000L/CLOCKS_PER_SEC));return base;}
#define TIME_UTC 1
#define timespec_get SilTimespecGet
#define MockRtd_CanTransmitNext SilCaptureCanTransmitNext
#include "vss_integ_bus.c"
#undef MockRtd_CanTransmitNext
#include "wire_io.h"
extern int MockRtd_CanTransmitNext(uint8 instance,MockCanFrame *out);
extern uint32_t VssTime_NowMs32(void);
static FILE *status_output;
void SilVssStatusOpen(const char *path) { status_output=fopen(path,"w"); }
void SilVssStatusClose(void) { if(status_output) fclose(status_output); }
int SilCaptureCanTransmitNext(uint8 instance,MockCanFrame *out)
{
    int result=MockRtd_CanTransmitNext(instance,out);
    if(result>=0 && status_output && out->id==0x340U){
        SilRow r={0};strcpy(r.label,"vss_service");r.at=VssTime_NowMs32();r.id=out->id;r.fd=out->fd;r.brs=out->brs;r.dlc=out->dlc;r.len=out->length;
        memcpy(r.bytes,out->data,r.len);sil_write(status_output,&r);
    }
    return result;
}
int SilVssInject(const SilRow *r)
{
    NetWireCanEnvelope e={0};e.standard_id=(uint16_t)r->id;e.fdf=r->fd!=0U;e.brs=r->brs!=0U;e.dlc=(uint8_t)r->dlc;e.length=r->len;
    memcpy(e.bytes,r->bytes,r->len);return inject(&e)?1:0;
}
