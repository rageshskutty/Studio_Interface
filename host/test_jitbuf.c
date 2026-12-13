#include "test.h"
#include "jitbuf.h"
#include <string.h>

static void blk(int32_t *b, uint32_t seq) { for (int i = 0; i < 64; i++) b[i] = (int32_t)(seq * 1000 + i); }

int main(void)
{
    jitbuf_t j; int32_t b[64], o[64];
    jitbuf_init(&j, 1, 64);
    /* before anything arrives: zeros, not counted as underrun */
    jitbuf_get(&j, o); CHECK(o[0] == 0 && j.underruns == 0, "pre-start");
    blk(b, 100); jitbuf_put(&j, 100, b);
    jitbuf_get(&j, o); CHECK(!j.started, "waits depth=1 block");
    blk(b, 101); jitbuf_put(&j, 101, b);
    jitbuf_get(&j, o); CHECK(j.started && o[0] == 100000, "plays 100: %d", o[0]);
    /* reorder: 103 before 102 */
    blk(b, 103); jitbuf_put(&j, 103, b);
    blk(b, 102); jitbuf_put(&j, 102, b);
    jitbuf_get(&j, o); CHECK(o[0] == 101000, "101");
    jitbuf_get(&j, o); CHECK(o[0] == 102000, "102");
    jitbuf_get(&j, o); CHECK(o[0] == 103000, "103");
    /* loss: 104 missing -> zeros + underrun, then 105 plays */
    blk(b, 105); jitbuf_put(&j, 105, b);
    jitbuf_get(&j, o); CHECK(o[0] == 0 && j.underruns == 1, "underrun");
    jitbuf_get(&j, o); CHECK(o[0] == 105000, "105 after loss");
    /* late packet 104 is rejected */
    blk(b, 104); CHECK(!jitbuf_put(&j, 104, b) && j.rx_late == 1, "late");
    /* duplicate */
    blk(b, 106); jitbuf_put(&j, 106, b);
    CHECK(!jitbuf_put(&j, 106, b) && j.rx_dup == 1, "dup");
    /* sequence wrap-around */
    jitbuf_init(&j, 0, 64);
    for (uint32_t s = 0xFFFFFFFEu, k = 0; k < 4; k++, s++) { blk(b, s); jitbuf_put(&j, s, b); jitbuf_get(&j, o); CHECK(o[1] == (int32_t)(s * 1000 + 1), "wrap %u", s); }
    TEST_END();
}
