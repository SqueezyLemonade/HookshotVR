#ifndef CODEX_GEAR_GESTURES
#define CODEX_GEAR_GESTURES
typedef struct { int armed, blocked; int64_t at, cooldown; float top; } CodexForehead;
/* Head-relative metres. Require entering the forehead zone, then a real
   downward stroke; holding a hand at the face never repeats the action. */
static int codex_forehead_step(CodexForehead *s,int64_t now,int allowed,int valid,float x,float y,float ahead) {
    if(!allowed||!valid||!isfinite(x)||!isfinite(y)||!isfinite(ahead)) {s->armed=0;s->blocked=0;return 0;}
    const int near=fabsf(x)<.30f&&ahead>-.08f&&ahead<.48f&&y>-.45f&&y<.40f;
    if(!near){s->armed=s->blocked=0;return 0;}
    if(s->blocked||now<s->cooldown)return 0;
    if(!s->armed){if(y>-.12f){s->armed=1;s->at=now;s->top=y;}return 0;}
    if(now<s->at||now-s->at>650000000LL){s->armed=0;s->blocked=1;return 0;}
    if(y>s->top)s->top=y;
    if(s->top-y>.12f&&now-s->at>=70000000LL){s->armed=0;s->blocked=1;s->cooldown=now+900000000LL;return 1;}
    return 0;
}
typedef struct {int was,count; int64_t first,last,cooldown;} CodexTripleA;
static int codex_triple_a(CodexTripleA *s,int64_t now,int allowed,int still,int down) {
    const int rise=down&&!s->was;s->was=down;
    if(!allowed||!still){s->count=0;return 0;}
    if(now<s->cooldown)return 0;
    if(s->count&&(now<s->last||now-s->last>350000000LL||now-s->first>750000000LL))s->count=0;
    if(!rise)return 0;
    if(!s->count)s->first=now;
    s->last=now;
    if(++s->count==3){s->count=0;s->cooldown=now+1000000000LL;return 1;}
    return 0;
}
#endif
