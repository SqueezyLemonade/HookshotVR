#ifndef CODEX_HAMMER_POSE_H
#define CODEX_HAMMER_POSE_H
#include <math.h>
#include <string.h>
typedef struct {int have,two,off_blocked;float z[3],x[3],support_along;int64_t at;} CodexHammerPose;
static float codex_hammer_dot(const float*a,const float*b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
static int codex_hammer_unit(float*v){float n=sqrtf(codex_hammer_dot(v,v));if(!isfinite(n)||n<.0001f)return 0;for(int k=0;k<3;k++)v[k]/=n;return 1;}
static int codex_hammer_latch_visible(CodexHammerPose*s,const float o[3],const float r[9],const float hand[3]){
 if(s->two||s->off_blocked)return s->two;
 float d[3],axis[3];for(int k=0;k<3;k++){axis[k]=r[3*k+2];d[k]=hand[k]-o[k];}
 float along=codex_hammer_dot(d,axis),radial=fmaxf(0,codex_hammer_dot(d,d)-along*along);
 if(along>.17f&&along<.70f&&radial<.12f*.12f){s->two=1;s->support_along=along;return 1;}
 return 0;
}
/* Main grip is the pivot. Offhand grabs only the physical handle, then guides
   its axis until released. Tracking gaps reset instead of sweeping a teleport.
   Both renderer and native collision receive this exact filtered transform. */
static int codex_hammer_pose(CodexHammerPose*s,const float main[3],const float raw_r[9],const float off[3],int off_valid,int off_grip,int64_t now,float o[3],float r[9]){
 float z[3],x[3],d[3];for(int k=0;k<3;k++)z[k]=raw_r[3*k+2],x[k]=raw_r[3*k],d[k]=off[k]-main[k];
 if(!codex_hammer_unit(z))return 0;
 float along=codex_hammer_dot(d,z),side2=fmaxf(0,codex_hammer_dot(d,d)-along*along);
 if(!off_valid||!off_grip){s->two=0;s->off_blocked=0;}
 else if(!s->two&&!s->off_blocked&&along>.12f&&along<.65f&&side2<.12f*.12f){s->two=1;s->support_along=sqrtf(codex_hammer_dot(d,d))+.05f;}
 if(s->two){float n=sqrtf(codex_hammer_dot(d,d));if(n>.06f&&n<1.5f)for(int k=0;k<3;k++)z[k]=d[k]/n;}
 float dt=(now-s->at)*1e-9f;
 if(s->have&&dt>0&&dt<.15f){float a=1-expf(-dt/(s->two?.012f:.24f));for(int k=0;k<3;k++)z[k]=s->z[k]+(z[k]-s->z[k])*a;}
 if(!codex_hammer_unit(z))return 0;
 float dot=codex_hammer_dot(x,z);for(int k=0;k<3;k++)x[k]-=dot*z[k];
 if(!codex_hammer_unit(x)){x[0]=fabsf(z[1])<.9f?0:1;x[1]=fabsf(z[1])<.9f?1:0;x[2]=0;dot=codex_hammer_dot(x,z);for(int k=0;k<3;k++)x[k]-=dot*z[k];if(!codex_hammer_unit(x))return 0;}
 /* Transport the previous roll with the shaft instead of rebuilding it from
    an unfiltered controller axis that can become parallel during a downswing. */
 if(s->have&&dt>0&&dt<.15f){
  float v[3]={s->z[1]*z[2]-s->z[2]*z[1],s->z[2]*z[0]-s->z[0]*z[2],s->z[0]*z[1]-s->z[1]*z[0]};
  float c=codex_hammer_dot(s->z,z),a[3],b[3],transport[3];
  for(int k=0;k<3;k++)transport[k]=s->x[k];
  if(c>-.999f){
   a[0]=v[1]*s->x[2]-v[2]*s->x[1];a[1]=v[2]*s->x[0]-v[0]*s->x[2];a[2]=v[0]*s->x[1]-v[1]*s->x[0];
   b[0]=v[1]*a[2]-v[2]*a[1];b[1]=v[2]*a[0]-v[0]*a[2];b[2]=v[0]*a[1]-v[1]*a[0];
   for(int k=0;k<3;k++)transport[k]+=a[k]+b[k]/(1+c);
  }
  dot=codex_hammer_dot(transport,z);for(int k=0;k<3;k++)transport[k]-=dot*z[k];
  if(codex_hammer_unit(transport)){
   float cross[3]={transport[1]*x[2]-transport[2]*x[1],transport[2]*x[0]-transport[0]*x[2],transport[0]*x[1]-transport[1]*x[0]};
   float roll=atan2f(codex_hammer_dot(cross,z),codex_hammer_dot(transport,x))*(1-expf(-dt/.10f));
   roll=fmaxf(-3.f*dt,fminf(3.f*dt,roll));float cs=cosf(roll),sn=sinf(roll);
   float around[3]={z[1]*transport[2]-z[2]*transport[1],z[2]*transport[0]-z[0]*transport[2],z[0]*transport[1]-z[1]*transport[0]};
   for(int k=0;k<3;k++)x[k]=transport[k]*cs+around[k]*sn;
  }
 }
 for(int k=0;k<3;k++)s->x[k]=x[k];
 float y[3]={z[1]*x[2]-z[2]*x[1],z[2]*x[0]-z[0]*x[2],z[0]*x[1]-z[1]*x[0]};
 /* Clockwise roll of the hammer head around its shaft; collision uses the
    same axes, so the native head's -x offset turns with the visible model. */
 const float c=.2588190451f,sn=-.9659258263f;
 for(int k=0;k<3;k++){float old_x=x[k];x[k]=c*old_x+sn*y[k];y[k]=-sn*old_x+c*y[k];}
 for(int k=0;k<3;k++){r[3*k]=x[k];r[3*k+1]=y[k];r[3*k+2]=z[k];o[k]=main[k]-.05f*z[k];s->z[k]=z[k];}
 s->have=1;s->at=now;return 1;
}
#endif
