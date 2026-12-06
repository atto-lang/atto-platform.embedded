/* Serialized actual C mailbox, independent shift-queue oracle. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "ores_embedded_mailbox.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void check(const ores_embedded_mailbox *box,
                  const ores_embedded_message *q, size_t n) {
    size_t avail=99,len=99;
    assert(ores_embedded_count(box)==n);
    assert(ores_embedded_remaining_capacity(box,&avail)==ORES_EMBEDDED_OK);
    assert(avail==ORES_EMBEDDED_QUEUE_CAPACITY-n);
    assert(ores_embedded_peek_length(box,&len)==(n?ORES_EMBEDDED_OK:ORES_EMBEDDED_EMPTY));
    assert(len==(n?q[0].length:0));
    /* Compare all live payloads, not just the head. Inactive slots are scrubbed. */
    for(size_t i=0;i<ORES_EMBEDDED_QUEUE_CAPACITY;i++){
        const ores_embedded_message *slot=&box->slots[(box->head+i)%ORES_EMBEDDED_QUEUE_CAPACITY];
        if(i<n){
            assert(slot->length==q[i].length);
            assert(memcmp(slot->bytes,q[i].bytes,sizeof slot->bytes)==0);
        }else{
            const unsigned char *raw=(const unsigned char *)(const void *)slot;
            for(size_t j=0;j<sizeof *slot;j++)assert(raw[j]==0);
        }
    }
}
static void push(ores_embedded_mailbox *box,ores_embedded_message *q,size_t *n,
                 size_t length,unsigned char value){
    unsigned char data[ORES_EMBEDDED_MESSAGE_BYTES];
    memset(data,value,sizeof data);
    ores_embedded_mailbox before;
    memcpy(&before,box,sizeof before);
    const ores_embedded_status expected=*n==ORES_EMBEDDED_QUEUE_CAPACITY?ORES_EMBEDDED_FULL:ORES_EMBEDDED_OK;
    assert(ores_embedded_push(box,length?data:NULL,length)==expected);
    if(expected==ORES_EMBEDDED_OK){
        memset(&q[*n],0,sizeof q[*n]);
        q[*n].length=(uint16_t)length;
        memcpy(q[*n].bytes,data,length);
        ++*n;
    }else assert(memcmp(&before,box,sizeof before)==0);
}
static void pop(ores_embedded_mailbox *box,ores_embedded_message *q,size_t *n,size_t cap){
    unsigned char out[ORES_EMBEDDED_MESSAGE_BYTES];
    memset(out,0xa5,sizeof out);
    size_t written=99;
    ores_embedded_mailbox before;
    memcpy(&before,box,sizeof before);
    const ores_embedded_status expected=*n==0?ORES_EMBEDDED_EMPTY:
        cap<q[0].length?ORES_EMBEDDED_BUFFER_TOO_SMALL:ORES_EMBEDDED_OK;
    assert(ores_embedded_pop(box,out,cap,&written)==expected);
    if(expected==ORES_EMBEDDED_OK){
        assert(written==q[0].length);
        assert(memcmp(out,q[0].bytes,written)==0);
        memmove(q,q+1,(*n-1)*sizeof *q);
        --*n;
    }else{
        assert(written==0);
        assert(memcmp(&before,box,sizeof before)==0);
    }
    for(size_t i=written;i<sizeof out;i++)assert(out[i]==0xa5);
}
int main(void){
    unsigned histories=0,steps=0;
    for(unsigned offset=0;offset<8;offset++)for(unsigned seed=0;seed<=8;seed++)
    for(unsigned code=0;code<1296;code++){
        ores_embedded_mailbox box;
        ores_embedded_message q[8];
        size_t n=0;
        assert(ores_embedded_init(&box)==ORES_EMBEDDED_OK);
        for(unsigned i=0;i<offset;i++){push(&box,q,&n,1,7);pop(&box,q,&n,64);}
        for(unsigned i=0;i<seed;i++)push(&box,q,&n,i%2?64:1,(unsigned char)(i+1));
        check(&box,q,n);
        unsigned x=code;
        for(unsigned i=0;i<4;i++,x/=6){
            switch(x%6){
                case 0:push(&box,q,&n,0,0);break;
                case 1:push(&box,q,&n,1,0x42);break;
                case 2:push(&box,q,&n,64,0x99);break;
                case 3:pop(&box,q,&n,64);break;
                case 4:pop(&box,q,&n,0);break;
                default:assert(ores_embedded_init(&box)==ORES_EMBEDDED_OK);n=0;break;
            }
            check(&box,q,n);steps++;
        }
        while(n){pop(&box,q,&n,64);check(&box,q,n);}
        pop(&box,q,&n,64);
        histories++;
    }
    assert(histories==93312&&steps==373248);
    printf("EMBEDDED_MAILBOX_HISTORY_PASS histories=%u steps=%u\n",histories,steps);
    return 0;
}
