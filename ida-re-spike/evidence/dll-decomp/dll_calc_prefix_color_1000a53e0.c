// requested: calc_prefix_color
// resolved: calc_prefix_color @ 1000a53e0


ulonglong calc_prefix_color(undefined8 param_1)

{
  uint uVar1;
  longlong lVar2;
  longlong lVar3;
  
                    /* 0xa53e0  139  calc_prefix_color */
  lVar3 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  lVar2 = FUN_10013ab00(lVar3 + 0x538,param_1);
  if ((lVar2 != 0) && (*(char *)(lVar2 + 0xb8) == '\x01')) {
    return 8;
  }
  uVar1 = FUN_10006d8f0(lVar3,param_1,0);
  if ((uVar1 & 0x600) == 0x400) {
    return 0x406;
  }
  if ((uVar1 & 0x600) != 0x600) {
    return 7;
  }
  lVar3 = FUN_10021b5c0(lVar3,param_1);
  if (lVar3 == 0) {
    return 5;
  }
  if ((*(ulonglong *)(lVar3 + 0x10) & 4) == 0) {
    return *(ulonglong *)(lVar3 + 0x10) >> 0xd & 8 | 4;
  }
  return 3;
}

