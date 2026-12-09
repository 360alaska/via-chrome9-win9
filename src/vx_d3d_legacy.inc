/* Win9x legacy callbacks, included in vx_d3d_hal.c to share context ownership
 * and its single callback lock: SceneCapture and Clear (the DirectX 3 drawing callbacks are gone, .813). */
static context_slot *legacy_context(uint32_t handle,HRESULT *hr) {
 context_slot *c=find(handle);vx3dn_info i={0}; /* v10.367 (audit): read in the failure branch when the INFO call failed */
 *hr=VX_D3D_CONTEXT_BAD;
 if(!c)return 0;
 if(!call(VX_IOCTL_3DN_INFO,0,0,&i,sizeof(i)))i.ready=0;
 /* .875 (CRITIQUE_R10_872 R10-38): as dp2_impl: a "not ready" loss of the same generation healed, kept bindings looked at, and a failed
  * revive clears the transient mark and the INFO cache */
 if(c->core.lost&&c->lost_tr&&i.ready&&i.generation==c->core.generation){c->core.lost=0;c->lost_tr=0;}
 if(i.ready&&i.generation==c->core.generation)kept_unbound(c);
 if((!i.ready||i.generation!=c->core.generation||c->core.lost)&&!revive(c,&i)) { /* .870 (CRITIQUE_R9_868 R9-22): revived as DrawPrimitives2 does (a DirectX 5/6 game clearing first after Alt+Tab got lost surfaces a draw would have brought back) */
  c->lost_tr=(!c->core.lost||c->lost_tr)&&!i.ready&&i.generation==c->core.generation;ic_drop(); /* .880 (R10-115): a loss for not ready, same generation, keeps its mark (the self-heal above then takes it back) */
  if(d8_soft(c)){c->core.lost=0;d8_soft_calls++;*hr=DD_OK;return 0;} /* .880 (R10-113): a DirectX 8 device's call answered DD_OK, nothing done (the .837 A2 rule, as dp2_impl) */
  if(!c->core.lost)note_lost((!i.ready)?1:2,i.generation);
  c->core.lost=1;*hr=DDERR_SURFACELOST;return 0;
 }
 follow_targets(c); /* v10.166: flips move the chain's memory */
 if(c->core.lost){if(d8_soft(c)){c->core.lost=0;d8_soft_calls++;*hr=DD_OK;return 0;}*hr=DDERR_SURFACELOST;return 0;}
 *hr=DD_OK;return c;
}
static int readable(const void *p,uint32_t bytes) {
 return (!bytes || (p&&(uint32_t)p<=0xFFFFFFFFUL-bytes&&!IsBadReadPtr(p,bytes)));
}
/* .813: RenderState, RenderPrimitive and GetState deleted, with what only they used (legacy_mem, legacy_range, services, legacy_token):
 * with DrawPrimitives2 offered the DirectX 7+ runtime translates DirectX 3 execute buffers into DrawPrimitives2 commands itself (board,
 * .812 on the VX855: the DirectX 5 SDK's Tunnel under VXD3DMON, 75% of its triangles as INDEXEDTRIANGLELIST (3), the three callbacks
 * called 0 times; WinTune and 3DMark 2001 0 too). Their entries in the callback table are NULL. The README's floor is DirectX 7; DirectX 5
 * (no DrawPrimitives2) is not supported */
volatile uint32_t vx_d3d_scenes; /* .885 (S115): SceneCapture calls (BeginScene / EndScene: rs_resync looks again) */
DWORD WINAPI VX_D3D_Scene(vx_ddi_scene *p) {
 context_slot *c;
 vx_d3d_scenes++;
 if(!p)return DDHAL_DRIVER_NOTHANDLED;
 if(!cb_enter()){p->ddrval=DDERR_WASSTILLDRAWING;return DDHAL_DRIVER_HANDLED;}
 c=legacy_context(p->dwhContext,&p->ddrval);if(c&&p->dwFlag>1)p->ddrval=DDERR_INVALIDPARAMS;
 record(10,p->ddrval);cb_leave();return DDHAL_DRIVER_HANDLED; /* .880 (R10-138): SceneCapture's own slot (6 is CreateSurfaceEx's: a failed BeginScene showed as one) */
}
DWORD WINAPI VX_D3D_Clear(vx_ddi_clear *p) {
 vx3dn_packet *const qq=vx_d3d_legacy_packet(); /* .849 (15b): in the core's locked block. v10.237: static, used only under callback_lock */
 context_slot *c;vx3dn_rect r;uint32_t j,n,color,rc,completed=0,fp[VX_FPSAVE];
 if(!p)return DDHAL_DRIVER_NOTHANDLED;
 if(!cb_enter()){p->ddrval=DDERR_WASSTILLDRAWING;return DDHAL_DRIVER_HANDLED;}
 save_fp(fp);
 c=legacy_context(p->dwhContext,&p->ddrval);
 if(c) {
  p->ddrval=DDERR_INVALIDPARAMS;
  if(p->dwNumRects>4096||(p->dwFlags&~3UL)||
     !readable(p->lpRects,p->dwNumRects*16)||((p->dwFlags&2)&&!c->core.depth.format))goto done_clear;
  /* .852 (849I 36g): no target bound (its DestroySurface went): skipped, as the DP2 clear does (the VxD refused it: INVALIDPARAMS).
   * .900I (CRITIQUE_R18B R10-453): before the rectangles are checked (against a width and height of 0 every one failed: INVALIDPARAMS) */
  if(!c->core.target.format){p->ddrval=DD_OK;goto done_clear;}
  /* Validate the complete rectangle array before the first clear. */
  for(j=0;j<p->dwNumRects;j++) {
   memcpy(&r,p->lpRects+j,16);
   if(r.left<0||r.top<0||r.right<r.left||r.bottom<r.top||
      (uint32_t)r.right>c->core.target.width||(uint32_t)r.bottom>c->core.target.height)goto done_clear;
  }
  memset(qq,0,sizeof(*qq));qq->cb=sizeof(*qq);qq->abi=VX3DN_ABI;qq->arm=VX3DN_ARM;
  qq->op=VX3DN_CLEAR;qq->generation=c->core.generation;qq->target=c->core.target;qq->depth=c->core.depth;
  qq->z_func=1;qq->write_mask=15;qq->clear_flags=p->dwFlags;qq->clear_depth=p->dwFillDepth;color=p->dwFillColor;
  if(qq->target.format==VX3DN_RGB565) {
   uint32_t rr=(color>>11)&31,gg=(color>>5)&63,bb=color&31;
   color=0xFF000000UL|(((rr<<3)|(rr>>2))<<16)|(((gg<<2)|(gg>>4))<<8)|(bb<<3)|(bb>>2);
  }
  qq->clear_color=color;p->ddrval=DD_OK;
  if(!qq->clear_flags)goto done_clear;
  /* .663 (audit 04): the held draws first (the clear went ahead of them); a failure to send them is this call's answer */
  /* .737 (review audit #12): only this process's own held draws are sent (its handle); an ended process's are dropped, another running one's left */
  if(vx_d3d_held()&&hold_dead()){vx_d3d_hold_drop();hold_why[6]++;}
  if(vx_d3d_held()&&hold_is_me()){const int mine=vx_d3d_hold_is(&c->core);uint32_t hr=hold_send_here();if(hr&&mine){p->ddrval=(HRESULT)hr;goto done_clear;}} /* .852 (849I 36d): another context's held failure is not this clear's answer */
  n=p->dwNumRects?p->dwNumRects:1;
  for(j=0;j<n;j++) {
   if(p->dwNumRects)memcpy(&qq->clip,p->lpRects+j,16);else qq->clip=c->core.state.viewport;
   /* .880 (R10-114): clamped to the target, empty rectangles skipped (a viewport larger than the target, or an empty rectangle, was refused by
    * the VxD and the context dropped) */
   if(qq->clip.left<0)qq->clip.left=0;if(qq->clip.top<0)qq->clip.top=0;
   if(qq->clip.right>(int32_t)c->core.target.width)qq->clip.right=(int32_t)c->core.target.width;if(qq->clip.bottom>(int32_t)c->core.target.height)qq->clip.bottom=(int32_t)c->core.target.height;
   if(qq->clip.right<=qq->clip.left||qq->clip.bottom<=qq->clip.top){completed++;continue;}
   rc=vx_d3d_submit_result(&c->core,native_submit(c,qq),completed);
   if(rc){p->ddrval=(HRESULT)rc;break;}
   completed++;
  }
 }
done_clear:
 record(9,p->ddrval);restore_fp(fp);cb_leave();return DDHAL_DRIVER_HANDLED;
}
