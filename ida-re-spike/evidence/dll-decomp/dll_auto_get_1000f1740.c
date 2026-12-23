// requested: auto_get
// resolved: auto_get @ 1000f1740


longlong auto_get(undefined4 *param_1,longlong param_2,longlong param_3)

{
  longlong lVar1;
  longlong lVar2;
  uint auStackX_8 [2];
  
                    /* 0xf1740  72  auto_get */
  auStackX_8[0] = 0;
  lVar1 = *(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x5e0);
  do {
    lVar2 = FUN_1000ee960(lVar1,param_2,param_3,auStackX_8,3);
    if (lVar2 != -1) {
      if (param_1 != (undefined4 *)0x0) {
        *param_1 = *(undefined4 *)(&UNK_1019972e0 + (longlong)(int)auStackX_8[0] * 4);
      }
      return lVar2;
    }
    auStackX_8[0] = auStackX_8[0] + 1;
  } while ((int)auStackX_8[0] < 0xe);
  if ((param_2 == 0) && (param_3 == -1)) {
    auStackX_8[0] = *(uint *)(lVar1 + 0x74) | 0x3fff;
    FUN_1000eae10(lVar1 + 0x74,auStackX_8,0x74);
    *(undefined4 *)(lVar1 + 0x58) = 2;
  }
  return -1;
}

