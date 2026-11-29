#ifndef NL_FADE_H
#define NL_FADE_H
/* Crossfade ramps for the shared audio callback (v1.21).
 *
 * A tiny pure state machine: the UI thread arms ramps, the audio
 * thread advances them one block at a time with fade_block() and
 * lerps the returned start/end gains across the block. Ramps are
 * counted in frames, so a fade-in lands on exactly 1.0 and a
 * fade-out on exactly 0.0 - no float-accumulation drift. A
 * fade-out armed mid-fade-in starts from the level the fade-in
 * had actually reached. When no ramp is running and the level is
 * 1, fade_block() reports 1.0/1.0 and the callback skips the gain
 * pass entirely - crossfade off is a bit-exact pass-through, the
 * same discipline as the EQ's flat state. A completed fade-out
 * leaves the level at 0 (still "active") so the tail stays silent
 * until the next track resets the state.
 *
 * No SDL dependency: host-tested (tests/test_fade.c). */
typedef struct {
    float level;     /* current gain, 0..1 */
    float out_from;  /* level the running fade-out started from */
    long in_total, in_done;
    long out_total, out_done;
    int mode;        /* 0 idle, 1 fading in, 2 fading out */
} FadeState;

void fade_reset(FadeState *f);          /* level 1, idle */
/* Start a track: level drops to 0 and ramps up over in_frames
 * frames; in_frames<=0 means no fade (level 1 at once). */
void fade_begin_in(FadeState *f,long in_frames);
/* Ramp from the current level down to 0 over out_frames frames;
 * out_frames<=0 drops to 0 immediately. */
void fade_arm_out(FadeState *f,long out_frames);
/* Advance the ramp by `frames` frames; *g0 receives the gain at
 * the first frame of the block, *g1 the gain at its last frame
 * (equal when frames<=1 or the level does not change). */
void fade_block(FadeState *f,long frames,float *g0,float *g1);
int fade_active(const FadeState *f);    /* a ramp is running or level<1 */
#endif
