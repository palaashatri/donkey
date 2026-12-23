// requested: dirtree_traverse
// resolved: dirtree_traverse @ 10033c1e0


longlong dirtree_traverse(longlong param_1,longlong *param_2)

{
  ulonglong uVar1;
  longlong lVar2;
  longlong lVar3;
  ulonglong uVar4;
  longlong lVar5;
  undefined8 uStack_38;
  undefined8 uStack_30;
  ulonglong uStack_28;
  ulonglong uStack_20;
  
                    /* 0x33c1e0  370  dirtree_traverse */
  uStack_38 = 0xffffffffffffffff;
  uVar4 = 0;
  uStack_30 = 0;
  lVar2 = (**(code **)(*param_2 + 8))(param_2,&uStack_38,0x101f6ccd0);
  if ((((lVar2 == 0) && (uRam0000000101f6ccd0 != 0xffffffffffffffff)) &&
      (cRam0000000101f6ccd8 != '\0')) && (uRam0000000101f6ccd0 < *(ulonglong *)(param_1 + 0x38))) {
    lVar5 = uRam0000000101f6ccd0 * 0xc0 + *(longlong *)(param_1 + 0x30);
    FUN_10033b2e0(param_1,uRam0000000101f6ccd0,lVar5,0);
    uVar1 = *(ulonglong *)(lVar5 + 0x20);
    uStack_28 = uRam0000000101f6ccd0;
    if (uVar1 != 0) {
      lVar3 = 0;
      lVar2 = 0;
      do {
        if (lVar2 != 0) {
          return lVar2;
        }
        uStack_20 = uVar4;
        lVar2 = FUN_10033b5c0(param_1,&uStack_28,*(longlong *)(lVar5 + 0x18) + lVar3,param_2);
        uVar4 = uVar4 + 1;
        lVar3 = lVar3 + 9;
      } while (uVar4 < uVar1);
    }
  }
  return lVar2;
}

