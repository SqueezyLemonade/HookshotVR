#ifndef CODEX_HAMMER_CONTACT_POSE_H
#define CODEX_HAMMER_CONTACT_POSE_H
static void codex_hammer_cross(const float*a,const float*b,float*out){
 out[0]=a[1]*b[2]-a[2]*b[1];out[1]=a[2]*b[0]-a[0]*b[2];out[2]=a[0]*b[1]-a[1]*b[0];
}
/* Keep the primary grip fixed. Project the head onto the contact plane by
   rotating the rigid tool about that grip, never by dragging the hands. */
static int codex_hammer_contact_pose(float o[3],float r[9],const float hit[3],const float normal[3]){
 float pivot[3],v[3],delta[3];
 for(int k=0;k<3;k++){pivot[k]=o[k]+.05f*r[3*k+2];v[k]=-.2f*r[3*k]+r[3*k+2];delta[k]=pivot[k]-hit[k];}
 float length=sqrtf(codex_hammer_dot(v,v)),required=.325f-codex_hammer_dot(delta,normal);
 if(required<=codex_hammer_dot(v,normal))return 0;
 if(required>=length-.001f)return -1; /* impossible while preserving grip */
 float tangent[3],n=codex_hammer_dot(v,normal);
 for(int k=0;k<3;k++)tangent[k]=v[k]-normal[k]*n;
 if(!codex_hammer_unit(tangent)){
  for(int k=0;k<3;k++)tangent[k]=r[3*k];
  n=codex_hammer_dot(tangent,normal);for(int k=0;k<3;k++)tangent[k]-=normal[k]*n;
  if(!codex_hammer_unit(tangent))return -1;
 }
 float target[3],u[3],w[3],turn[3];float span=sqrtf(fmaxf(0,length*length-required*required));
 for(int k=0;k<3;k++){u[k]=v[k]/length;target[k]=normal[k]*required+tangent[k]*span;w[k]=target[k]/length;}
 float c=codex_hammer_dot(u,w);if(c<-.999f)return -1;
 codex_hammer_cross(u,w,turn);
 for(int j=0;j<3;j++){
  float axis[3]={r[j],r[3+j],r[6+j]},a[3],b[3];codex_hammer_cross(turn,axis,a);codex_hammer_cross(turn,a,b);
  for(int k=0;k<3;k++)r[3*k+j]=axis[k]+a[k]+b[k]/(1+c);
 }
 for(int k=0;k<3;k++)o[k]=pivot[k]-.05f*r[3*k+2];return 1;
}
#endif
