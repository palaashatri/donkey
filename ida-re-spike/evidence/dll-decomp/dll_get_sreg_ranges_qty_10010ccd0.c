// requested: get_sreg_ranges_qty
// resolved: get_sreg_ranges_qty @ 10010ccd0


undefined4 get_sreg_ranges_qty(int param_1)

{
  longlong lVar1;
  
                    /* 0x10ccd0  794  get_sreg_ranges_qty */
  lVar1 = (*(longlong **)(lRam0000000101fddb40 + 0x668))[2];
  if ((param_1 < *(int *)(lVar1 + 0x44)) || (*(int *)(lVar1 + 0x48) < param_1)) {
    return 0;
  }
  lVar1 = FUN_100107ac0(*(undefined8 *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x6c8));
  return *(undefined4 *)(lVar1 + 8);
}

