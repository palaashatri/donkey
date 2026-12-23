// requested: calc_fixup_size
// resolved: calc_fixup_size @ 10009db10


ulonglong calc_fixup_size(ushort param_1)

{
  longlong lVar1;
  
                    /* 0x9db10  129  calc_fixup_size */
  lVar1 = *(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x620);
  if ((short)param_1 < 0) {
    if ((param_1 & 0x7fff) == 0) {
      return 0xffffffff;
    }
    if (*(ulonglong *)(lVar1 + 0x18) <= (ulonglong)(param_1 & 0xffff7fff)) {
      return 0xffffffff;
    }
    lVar1 = *(longlong *)(*(longlong *)(lVar1 + 0x10) + (ulonglong)(param_1 & 0xffff7fff) * 0x10);
  }
  else {
    if (0xf < (ushort)(param_1 - 1)) {
      return 0xffffffff;
    }
    lVar1 = *(longlong *)(&UNK_1019945e0 + (ulonglong)param_1 * 8);
  }
  if (lVar1 == 0) {
    return 0xffffffff;
  }
  return (ulonglong)*(byte *)(lVar1 + 0x14);
}

