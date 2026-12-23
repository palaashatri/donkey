// requested: delete_all_xrefs_from
// resolved: delete_all_xrefs_from @ 1000b4b50


void delete_all_xrefs_from(ulonglong param_1,undefined1 param_2)

{
  longlong lVar1;
  ulonglong uStackX_8;
  longlong lStackX_18;
  longlong lStack_28;
  byte bStack_20;
  
                    /* 0xb4b50  313  delete_all_xrefs_from */
  lStack_28 = -1;
  bStack_20 = 0;
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  uStackX_8 = param_1;
  if (*(char *)(lVar1 + 0x731) == '\0') {
    FUN_1000acf00(lVar1,&lStack_28,param_1);
    while (lStack_28 != -1) {
      if (((bStack_20 & 0x20) == 0) && (1 < (byte)(bStack_20 - 4))) {
        FUN_1000acbc0(lVar1,uStackX_8,lStack_28);
      }
      FUN_1000ad200(lVar1,&lStack_28,uStackX_8);
    }
  }
  else {
    lStackX_18 = 1;
    if (param_1 <= *(ulonglong *)(*(longlong *)(lVar1 + 0x18) + 0x10)) {
      lStackX_18 = func_0x00010007c820();
      lStackX_18 = lStackX_18 - param_1;
    }
    FUN_1000ace60(&lStack_28,lVar1 + 0x5e0,uStackX_8,lStackX_18,&uStackX_8,&lStackX_18);
    while (lStack_28 != -1) {
      if (((bStack_20 & 0x20) == 0) && (1 < (byte)(bStack_20 - 4))) {
        FUN_1000acbc0(lVar1,uStackX_8,lStack_28);
      }
      FUN_1000ad160(&lStack_28,lVar1 + 0x5e0,uStackX_8,lStackX_18,&uStackX_8,&lStackX_18);
    }
  }
  FUN_1000b2310(lVar1,param_1,param_2);
  *(ulonglong *)(lVar1 + 0x700) = param_1;
  return;
}

