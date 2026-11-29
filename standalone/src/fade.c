#include "fade.h"

void fade_reset(FadeState *f) {
    if(!f) return;
    f->level=1.0f;
    f->out_from=1.0f;
    f->in_total=f->in_done=0;
    f->out_total=f->out_done=0;
    f->mode=0;
}
void fade_begin_in(FadeState *f,long in_frames) {
    if(!f) return;
    if(in_frames<=0) { fade_reset(f); return; }
    f->level=0.0f;
    f->in_total=in_frames;
    f->in_done=0;
    f->out_total=f->out_done=0;
    f->mode=1;
}
void fade_arm_out(FadeState *f,long out_frames) {
    if(!f) return;
    if(out_frames<=0 || f->level<=0.0f) {
        f->level=0.0f;
        f->mode=0;
        f->in_total=f->in_done=0;
        f->out_total=f->out_done=0;
        return;
    }
    f->out_from=f->level;
    f->out_total=out_frames;
    f->out_done=0;
    f->mode=2;
}
/* The level `done` frames into the current ramp. */
static float fade_level_at(const FadeState *f,long done) {
    if(f->mode==1) {
        if(done>=f->in_total) return 1.0f;
        if(done<=0) return 0.0f;
        return (float)done/(float)f->in_total;
    }
    if(f->mode==2) {
        if(done>=f->out_total) return 0.0f;
        if(done<=0) return f->out_from;
        return f->out_from*(float)(f->out_total-done)/(float)f->out_total;
    }
    return f->level;
}
void fade_block(FadeState *f,long frames,float *g0,float *g1) {
    float start,end;
    if(!f) { if(g0) *g0=1.0f; if(g1) *g1=1.0f; return; }
    if(f->mode==0 || frames<=0) {
        if(g0) *g0=f->level;
        if(g1) *g1=f->level;
        return;
    }
    long done=(f->mode==1?f->in_done:f->out_done);
    start=fade_level_at(f,done);
    long last=done+frames-1;
    end=fade_level_at(f,last);
    long ndone=done+frames;
    f->level=fade_level_at(f,ndone);
    if(f->mode==1) {
        f->in_done=ndone>=f->in_total?f->in_total:ndone;
        if(ndone>=f->in_total) f->mode=0;
    } else {
        f->out_done=ndone>=f->out_total?f->out_total:ndone;
        if(ndone>=f->out_total) f->mode=0;
    }
    if(g0) *g0=start;
    if(g1) *g1=end;
}
int fade_active(const FadeState *f) {
    if(!f) return 0;
    return f->mode!=0 || f->level<1.0f;
}
