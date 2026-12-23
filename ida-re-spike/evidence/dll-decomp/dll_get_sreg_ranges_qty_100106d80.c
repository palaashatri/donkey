// requested: get_sreg_ranges_qty
// resolved: get_sreg_ranges_qty @ 100106d80


undefined4 get_sreg_ranges_qty(int param_1)

{
  longlong lVar1;
  
                    /* 0x106d80  793  get_sreg_ranges_qty */
  lVar1 = (*(longlong **)(lRam0000000101fc2c48 + 0x5a8))[2];
  if ((param_1 < *(int *)(lVar1 + 0x44)) || (*(int *)(lVar1 + 0x48) < param_1)) {
    return 0;
  }
  lVar1 = FUN_100101d00(*(undefined8 *)(**(longlong **)(lRam0000000101fc2c48 + 0x5a8) + 0x608));
  return *(undefined4 *)(lVar1 + 8);
}

