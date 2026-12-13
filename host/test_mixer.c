#include "test.h"
#include "mixer.h"

int main(void)
{
    float dry[8] = { 0.1f, 0.2f, 0.3f, 0.4f, 0.5f, 0.6f, 0.7f, 0.8f };
    float wet[8] = { 0 }, play[8] = { 0 }, hp[8], line[8];
    mixer_cfg_t m = { { 1, 0 }, 0, 0, { 0, 0 }, 0 };
    mixer_process(&m, dry, wet, play, hp, line, 4);
    int ok = 1; for (int i = 0; i < 4; i++) ok &= hp[2 * i] == dry[2 * i] && hp[2 * i + 1] == dry[2 * i];
    CHECK(ok, "mic1 centred, unity -> both ears bit-exact");
    m = (mixer_cfg_t){ { 1, 1 }, 0, 0, { -1, 1 }, 0 };
    mixer_process(&m, dry, wet, play, hp, line, 4);
    ok = 1; for (int i = 0; i < 4; i++) ok &= hp[2 * i] == dry[2 * i] && hp[2 * i + 1] == dry[2 * i + 1];
    CHECK(ok, "hard pan L/R bit-exact");
    for (int i = 0; i < 8; i++) { play[i] = 0.25f; wet[i] = 0.5f; }
    m = (mixer_cfg_t){ { 0, 0 }, 1, 1, { 0, 0 }, 0 };
    mixer_process(&m, dry, wet, play, hp, line, 4);
    CHECK(hp[0] == 0.75f && line[0] == 0.25f, "wet only on headphones: hp %g line %g", hp[0], line[0]);
    TEST_END();
}
