#include "fade.h"
#include <stdio.h>
#include <math.h>
static int failures;
#define CHECK(cond) do{ if(!(cond)){ printf("FAIL %s:%d: %s\n",__FILE__,__LINE__,#cond); failures++; } }while(0)
static int feq(float a,float b) { return fabsf(a-b)<0.0001f; }
int main(void) {
    FadeState f;
    float g0,g1;
    /* Reset: unity, inactive, blocks pass 1/1. */
    fade_reset(&f);
    CHECK(!fade_active(&f));
    fade_block(&f,2048,&g0,&g1);
    CHECK(feq(g0,1.0f) && feq(g1,1.0f));
    /* Zero-length fade-in: unity at once. */
    fade_begin_in(&f,0);
    CHECK(!fade_active(&f));
    fade_block(&f,100,&g0,&g1);
    CHECK(feq(g0,1.0f) && feq(g1,1.0f));
    /* Fade-in over 100 frames in 10 blocks of 10: starts at 0,
     * rises monotonically, lands exactly on 1 and goes inactive. */
    fade_begin_in(&f,100);
    CHECK(fade_active(&f));
    float prev=-1.0f;
    for(int i=0;i<10;i++) {
        fade_block(&f,10,&g0,&g1);
        CHECK(g0>=prev);
        CHECK(g1>=g0 && g1<=1.0f);
        prev=g1;
    }
    CHECK(feq(f.level,1.0f));
    CHECK(!fade_active(&f));
    fade_block(&f,10,&g0,&g1);
    CHECK(feq(g0,1.0f) && feq(g1,1.0f));
    /* A block bigger than the whole ramp clamps at 1. */
    fade_begin_in(&f,50);
    fade_block(&f,500,&g0,&g1);
    CHECK(feq(g0,0.0f) && feq(f.level,1.0f) && !fade_active(&f));
    /* Single-frame blocks: g0==g1. */
    fade_begin_in(&f,10);
    fade_block(&f,1,&g0,&g1);
    CHECK(feq(g0,g1));
    /* Fade-out from full level over 40 frames reaches exactly 0. */
    fade_reset(&f);
    fade_arm_out(&f,40);
    CHECK(fade_active(&f));
    for(int i=0;i<4;i++) fade_block(&f,10,&g0,&g1);
    CHECK(feq(f.level,0.0f));
    /* Level 0 with no ramp still reports active: the callback must
     * keep applying the zero gain (silence) until the next track's
     * fade_begin_in / fade_reset replaces the state. */
    CHECK(fade_active(&f));
    fade_block(&f,10,&g0,&g1);
    CHECK(feq(g0,0.0f) && feq(g1,0.0f));
    /* Fade-out armed mid-fade-in starts from the current level,
     * not from 1: after 30 of 100 in-frames the level is 0.3, and
     * a 30-frame out-ramp removes exactly that. */
    fade_begin_in(&f,100);
    fade_block(&f,30,&g0,&g1);
    CHECK(f.level>0.29f && f.level<0.31f);
    fade_arm_out(&f,30);
    fade_block(&f,30,&g0,&g1);
    CHECK(feq(f.level,0.0f));
    /* Immediate fade-out: level 0 at once, no ramp. */
    fade_reset(&f);
    fade_arm_out(&f,0);
    CHECK(feq(f.level,0.0f));
    fade_block(&f,10,&g0,&g1);
    CHECK(feq(g0,0.0f) && feq(g1,0.0f));
    /* NULL tolerance. */
    fade_reset(NULL);
    fade_begin_in(NULL,10);
    fade_arm_out(NULL,10);
    fade_block(NULL,10,&g0,&g1);
    CHECK(feq(g0,1.0f) && feq(g1,1.0f));
    CHECK(!fade_active(NULL));
    if(failures) { printf("test_fade: %d FAILURES\n",failures); return 1; }
    printf("test_fade: all checks passed\n");
    return 0;
}
