/* .888 (CRITIQUE_R15C_888 R10-306b): the T&L state with its parked lights round-trips through vx_d3d_tnl_get / vx_d3d_tnl_set (a VXR
 * version 2 record 6), a version 1 record (the state alone) still loads, and a damaged count is refused. */
#include <stdio.h>
#include <stdlib.h>
#include "../src/vx_d3d_core.c"
static int fails;
static void ck(int ok,const char *w){printf("%s %s\n",ok?"ok":"WRONG",w);if(!ok)fails++;}
int main(void){
 static vx_d3d_context a,b;tnl_state *ta=tnl_of(&a),*tb;tnl_light l1,l2;uint32_t n,n1,np;uint8_t *buf;tnl_park_rec *pr;
 memset(&l1,0,sizeof(l1));memset(&l2,0,sizeof(l2));memset(&l1,0x11,sizeof(l1)<16?sizeof(l1):16);memset(&l2,0x22,sizeof(l2)<16?sizeof(l2):16);
 n1=vx_d3d_tnl_get(&a,0,0);ck(n1==sizeof(tnl_state)+4,"no parked lights: the state and a zero count");
 tnl_park_put(ta,9,&l1);tnl_park_put(ta,40,&l2);
 n=vx_d3d_tnl_get(&a,0,0);ck(n==sizeof(tnl_state)+4+2*sizeof(tnl_park_rec),"two parked lights: two records after the count");
 buf=(uint8_t*)malloc(n);ck(vx_d3d_tnl_get(&a,buf,n)==n,"get fills the buffer");ck(vx_d3d_tnl_get(&a,buf,n-1)==0,"a short buffer is refused");
 memcpy(&np,buf+sizeof(tnl_state),4);pr=(tnl_park_rec*)(void*)(buf+sizeof(tnl_state)+4);ck(np==2,"the count is 2");
 tnl_park_purge(ta);ck(tnl_park_count(ta)==0,"purged");
 tb=tnl_of(&b);ck(vx_d3d_tnl_set(&b,buf,n)==1,"set takes the version 2 form");
 ck(tnl_park_count(tb)==2&&tnl_park_find(tb,9)>=0&&tnl_park_find(tb,40)>=0,"both lights come back parked for the context, by index");
 ck(!memcmp(&tnl_park[tnl_park_find(tb,9)].l,&l1,sizeof(l1))&&!memcmp(&tnl_park[tnl_park_find(tb,40)].l,&l2,sizeof(l2)),"with their definitions");
 ck(vx_d3d_tnl_set(&b,buf,sizeof(tnl_state))==1&&tnl_park_count(tb)==0,"a version 1 record (the state alone) loads and clears the parked lights");
 np=0x40000001UL;memcpy(buf+sizeof(tnl_state),&np,4);ck(vx_d3d_tnl_set(&b,buf,n)==0,"a damaged count is refused (no size wrap)");
 np=3;memcpy(buf+sizeof(tnl_state),&np,4);ck(vx_d3d_tnl_set(&b,buf,n)==0,"a count that disagrees with the size is refused");
 free(buf);printf("test_park888: %d failure(s)\n",fails);return fails?1:0;}
