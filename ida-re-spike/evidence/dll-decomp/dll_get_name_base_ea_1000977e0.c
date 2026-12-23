// requested: get_name_base_ea
// resolved: get_name_base_ea @ 1000977e0


ulonglong get_name_base_ea(undefined8 param_1,ulonglong param_2)

{
  ulonglong uVar1;
  ulonglong uVar2;
  char cVar3;
  longlong lVar4;
  ulonglong *puVar5;
  longlong lVar6;
  ulonglong uVar7;
  undefined2 auStack_38 [2];
  uint uStack_34;
  longlong lStack_30;
  longlong lStack_28;
  longlong lStack_20;
  undefined8 uStack_18;
  
                    /* 0x977e0  695  get_name_base_ea */
  lVar6 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  if (param_2 == 0xffffffffffffffff) {
    return 0xffffffffffffffff;
  }
  if (*(longlong *)(lVar6 + 0x288) == 0) {
    lVar4 = 0;
    lStack_28 = -1;
    auStack_38[0] = 0;
    uStack_34 = 0;
    lStack_30 = 0;
    lStack_20 = 0;
    uStack_18 = 0;
    cVar3 = get_fixup(auStack_38,param_1);
    if ((cVar3 != '\0') && ((uStack_34 & 4) == 0)) {
      if ((uStack_34 & 1) == 0) {
        if (lStack_28 != -1) {
          lVar4 = sel2para(lStack_28);
          lVar4 = lVar4 << 4;
        }
      }
      else {
        lVar4 = lStack_30;
      }
      uVar7 = lStack_20 + lVar4 & *(ulonglong *)(*(longlong *)(lVar6 + 0x18) + 0x10);
      if ((uStack_34 & 2) != 0) {
        return uVar7;
      }
      puVar5 = (ulonglong *)FUN_100081160(lVar6,lStack_28);
      if ((puVar5 != (ulonglong *)0x0) &&
         ((lVar6 = FUN_10013ab00(lVar6 + 0x538,param_2), lVar6 == 0 ||
          (puVar5[6] != *(ulonglong *)(lVar6 + 0x30))))) {
        uVar1 = puVar5[1];
        if (param_2 == uVar1) {
          return param_2 - 1;
        }
        uVar2 = *puVar5;
        if (uVar7 == uVar2) {
          return uVar7;
        }
        if (param_2 < uVar2) {
          return uVar2;
        }
        if (uVar1 <= param_2) {
          return uVar1 - 1;
        }
      }
    }
  }
  return param_2;
}

