// requested: next_named_type
// resolved: next_named_type @ 1002859d0


longlong next_named_type(longlong param_1,longlong param_2,uint param_3)

{
  ulonglong uVar1;
  longlong lVar2;
  ulonglong uVar3;
  
                    /* 0x2859d0  1233  next_named_type */
  if (param_2 != 0) {
    if (param_1 == 0) {
      param_1 = *(longlong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 8);
    }
    lVar2 = *(longlong *)(param_1 + 0x38 + (ulonglong)(param_3 & 1) * 8);
    uVar1 = param_2 - 4;
    uVar3 = (ulonglong)*(uint *)(lVar2 + 0x14) + *(longlong *)(lVar2 + 0x20);
    if ((uVar1 < *(ulonglong *)(lVar2 + 0x20)) || (uVar3 <= uVar1)) {
      uVar1 = FUN_10027b590(lVar2,param_2,0);
    }
    if (uVar1 != 0) {
      uVar1 = FUN_10027f740();
      if (uVar1 < uVar3) {
        lVar2 = FUN_100283810(lVar2,uVar1);
        if (lVar2 != 0) {
          return lVar2 + 4;
        }
      }
    }
  }
  return 0;
}

