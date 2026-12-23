// requested: get_deref_color
// resolved: get_deref_color @ 100198f90


undefined8 get_deref_color(undefined8 param_1)

{
  longlong lVar1;
  undefined8 uVar2;
  byte bVar3;
  
                    /* 0x198f90  572  get_deref_color */
  lVar1 = FUN_10013ab00(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x538,param_1);
  if (lVar1 == 0) {
    return 0xc;
  }
  bVar3 = *(byte *)(lVar1 + 0x2a) & 2;
  if ((*(byte *)(lVar1 + 0x2a) & 1) == 0) {
    uVar2 = 0x1f;
    if (bVar3 != 0) {
      uVar2 = 0xf;
    }
    return uVar2;
  }
  uVar2 = 5;
  if (bVar3 != 0) {
    uVar2 = 0xe;
  }
  return uVar2;
}

