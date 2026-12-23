// requested: can_be_off32
// resolved: can_be_off32 @ 1000c3cc0


ulonglong can_be_off32(undefined8 param_1)

{
  char cVar1;
  uint uVar2;
  longlong lVar3;
  longlong lVar4;
  ulonglong uVar5;
  ulonglong uVar6;
  short asStack_38 [2];
  uint uStack_34;
  longlong lStack_30;
  longlong lStack_28;
  undefined8 uStack_20;
  longlong lStack_18;
  
                    /* 0xc3cc0  151  can_be_off32 */
  lVar4 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  uVar2 = FUN_10006d330(lVar4,param_1);
  uVar5 = (ulonglong)uVar2;
  asStack_38[0] = 0;
  uStack_34 = 0;
  lStack_30 = 0;
  lStack_28 = -1;
  uStack_20 = 0;
  lStack_18 = 0;
  cVar1 = func_0x00010009dcb0(asStack_38,param_1);
  if ((cVar1 == '\0') || ((uStack_34 & 4) != 0)) {
    cVar1 = func_0x00010009ddd0(0,param_1,4);
    if (cVar1 != '\0') {
      return 0xffffffffffffffff;
    }
  }
  else {
    if (asStack_38[0] != 4) {
      return 0xffffffffffffffff;
    }
    if ((uStack_34 & 1) == 0) {
      if (lStack_28 == -1) {
        lVar3 = 0;
      }
      else {
        lVar3 = sel2para();
        lVar3 = lVar3 << 4;
      }
    }
    else {
      lVar3 = lStack_30;
    }
    uVar5 = uVar5 + lVar3 & *(ulonglong *)(*(longlong *)(lVar4 + 0x18) + 0x10);
    cVar1 = is_spec_ea(uVar5);
    if (cVar1 == '\0') {
      uVar5 = uVar5 + lStack_18 & *(ulonglong *)(*(longlong *)(lVar4 + 0x18) + 0x10);
    }
  }
  if (uVar5 == 0) {
    return 0;
  }
  lVar4 = FUN_10013ab00(lVar4 + 0x538,uVar5);
  uVar6 = 0xffffffffffffffff;
  if (lVar4 != 0) {
    uVar6 = uVar5;
  }
  return uVar6;
}

