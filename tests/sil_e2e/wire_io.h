#ifndef SIL_WIRE_IO_H
#define SIL_WIRE_IO_H
#include <stdint.h>
#include <stdio.h>
#include <string.h>
/* Test artifact only: bytes are never interpreted or rebuilt at this boundary. */
typedef struct { char label[40]; unsigned at, id, fd, brs, dlc; size_t len; uint8_t bytes[256]; } SilRow;
static inline void sil_write(FILE *f, const SilRow *r)
{
    size_t i;
    fprintf(f, "%s %u %X %u %u %u ", r->label, r->at, r->id, r->fd, r->brs, r->dlc);
    for (i=0; i<r->len; ++i) fprintf(f,"%02X",r->bytes[i]);
    fputc('\n',f); fflush(f);
}
static inline int sil_read(FILE *f, SilRow *r)
{
    char hex[513]; size_t i; unsigned byte;
    if (fscanf(f,"%39s %u %x %u %u %u %512s",r->label,&r->at,&r->id,&r->fd,&r->brs,&r->dlc,hex)!=7) return 0;
    r->len=strlen(hex)/2U;
    if (r->len>sizeof(r->bytes) || strlen(hex)%2U!=0U) return -1;
    for(i=0;i<r->len;++i){ if(sscanf(hex+2U*i,"%2x",&byte)!=1) return -1; r->bytes[i]=(uint8_t)byte; }
    return 1;
}
#endif
