// requested: get_segm_qty
// resolved: get_segm_qty @ 100084510


undefined4 get_segm_qty(void)

{
  longlong lVar1;
  
                    /* 0x84510  774  get_segm_qty */
  lVar1 = *(longlong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x558);
  if (lVar1 == 0) {
    return 0;
  }
  return *(undefined4 *)(lVar1 + 8);
}

