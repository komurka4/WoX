#include "xeen/events.h"
#include "xeen/byte_order.h"
#include "xeen/mod/mod_rules.h" /* Mod Phase 009: owner decision Q1 (the partial final record, mod mode only) */
#include <string.h>
xeen_event_status xeen_events_decode(const uint8_t *records, size_t size, const uint8_t *texts,
                                     size_t text_size, xeen_event_index *out)
{
    return xeen_events_decode_mode(records, size, texts, text_size, XEEN_MOD_MODE_NONE, out);
}
xeen_event_status xeen_events_decode_mode(const uint8_t *records, size_t size, const uint8_t *texts,
                                          size_t text_size, unsigned mode, xeen_event_index *out)
{
    xeen_event_index next = {0};
    size_t offset = 0;
    if (!out || (!records && size) || (!texts && text_size)) {
        return XE_BAD_INPUT;
    }
    if (size > UINT16_MAX || text_size > UINT16_MAX) {
        return XE_CAPACITY;
    }
    /* Original 2C6CE is a do/while; empty input would read outside the buffer.
     * The native API defines empty input as an empty index. */
    while (offset < size) {
        size_t length = records[offset];
        xeen_event_record *r;
        if (length < 4u || length > 127u) {
            return XE_BAD_LENGTH;
        }
        if (length + 1u > size - offset &&
            (!xeen_rule_event_partial_final(mode) || size - offset < 5u)) {
            /* Mod Phase 009 (Q1): in mod mode a final record whose 4-byte header lies inside the stream is indexed,
             * as 2C6CE (mod 2C33A) indexes it; its offset then passes the end and the loop leaves */
            return XE_TRUNCATED;
        }
        if (next.record_count == XEEN_EVENT_MAX_RECORDS) {
            return XE_CAPACITY;
        }
        r = &next.records[next.record_count++];
        r->field1 = xeen_sign8(records[offset + 1u]);
        r->field2 = xeen_sign8(records[offset + 2u]);
        r->field3 = xeen_sign8(records[offset + 3u]);
        r->field4 = records[offset + 4u];
        r->offset = (uint16_t)offset;
        offset += length + 1u;
    }
    /* 2C661: zero the offset table then append position+1 at every NUL. */
    for (size_t i = 0; i < text_size; ++i) {
        if (!texts[i]) {
            if (next.text_terminators == XEEN_EVENT_MAX_TEXTS) {
                return XE_CAPACITY;
            }
            next.text_offsets[++next.text_terminators] = (uint16_t)(i + 1u);
        }
    }
    next.text_count = (uint8_t)next.text_terminators;
    *out = next;
    return XE_OK;
}
