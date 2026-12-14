#include "ores_embedded_mailbox.h"

/* Same bounded FIFO contract is exercised by host and freestanding builds. */
static int mailbox_smoke(void) {
    ores_embedded_mailbox box;
    uint8_t out[ORES_EMBEDDED_MESSAGE_BYTES];
    uint8_t in[ORES_EMBEDDED_MESSAGE_BYTES];
    size_t written, available, length;
    unsigned i, round;
    if (ores_embedded_init(&box) != ORES_EMBEDDED_OK) return 1;
    for (round = 0; round < 9u; ++round) {
        for (i = 0; i < ORES_EMBEDDED_QUEUE_CAPACITY; ++i) {
            unsigned j;
            for (j = 0; j < sizeof in; ++j) in[j] = (uint8_t)(round + i + j);
            if (ores_embedded_push(&box, in, sizeof in) != ORES_EMBEDDED_OK) return 2;
        }
        if (ores_embedded_push(&box, in, 1) != ORES_EMBEDDED_FULL) return 3;
        if (ores_embedded_remaining_capacity(&box, &available) != ORES_EMBEDDED_OK || available != 0) return 4;
        for (i = 0; i < ORES_EMBEDDED_QUEUE_CAPACITY; ++i) {
            unsigned j;
            if (ores_embedded_peek_length(&box, &length) != ORES_EMBEDDED_OK || length != sizeof in) return 5;
            if (ores_embedded_pop(&box, out, 1, &written) != ORES_EMBEDDED_BUFFER_TOO_SMALL || written != 0) return 6;
            if (ores_embedded_pop(&box, out, sizeof out, &written) != ORES_EMBEDDED_OK || written != sizeof out) return 7;
            for (j = 0; j < sizeof out; ++j) if (out[j] != (uint8_t)(round+i+j)) return 8;
        }
        /* Move the empty ring head/tail by one for each subsequent round. */
        if (ores_embedded_push(&box, NULL, 0) != ORES_EMBEDDED_OK) return 9;
        if (ores_embedded_pop(&box, NULL, 0, &written) != ORES_EMBEDDED_OK || written != 0) return 10;
        if (ores_embedded_count(&box) != 0) return 11;
        if (ores_embedded_pop(&box, out, sizeof out, &written) != ORES_EMBEDDED_EMPTY || written != 0) return 12;
    }
    return 0;
}

#ifdef ATTO_CORTEXM_LINK_SMOKE
extern uint32_t __stack_top;
volatile uint32_t mailbox_smoke_result;
void Reset_Handler(void) {
    mailbox_smoke_result = (uint32_t)mailbox_smoke();
    for (;;) { __asm__ volatile("nop"); }
}
__attribute__((used, section(".vectors")))
const uintptr_t vectors[2] = { (uintptr_t)&__stack_top, (uintptr_t)&Reset_Handler };
#else
int main(void) { return mailbox_smoke(); }
#endif
