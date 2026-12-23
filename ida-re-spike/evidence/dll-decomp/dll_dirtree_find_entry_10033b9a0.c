// requested: dirtree_find_entry
// resolved: dirtree_find_entry @ 10033b9a0


ulonglong dirtree_find_entry(undefined4 *param_1,longlong *param_2,ulonglong *param_3)

{
  longlong lVar1;
  ulonglong uVar2;
  longlong lVar3;
  ulonglong uVar4;
  longlong lVar5;
  longlong lVar6;
  ulonglong uStack_58;
  ulonglong uStack_50;
  undefined *puStack_48;
  undefined8 uStack_40;
  undefined8 uStack_38;
  ulonglong uStack_30;
  char cStack_28;
  
                    /* 0x33b9a0  342  dirtree_find_entry */
  puStack_48 = &UNK_1019bf8b8;
  uStack_40 = 0xffffffffffffffff;
  uStack_38 = -1;
  uStack_30 = *param_3;
  cStack_28 = (char)param_3[1];
  lVar1 = *param_2;
  uVar4 = 0;
  if ((uRam0000000101f6ccd0 == uStack_30) && (cRam0000000101f6ccd8 == cStack_28)) {
    uStack_40._0_4_ = 0xffffffff;
    uStack_40._4_4_ = 0xffffffff;
    uStack_38._0_4_ = 0;
    uStack_38._4_4_ = 0;
    uStack_38 = 0;
    uStack_40 = 0xffffffffffffffff;
  }
  else {
    if ((uRam0000000101f6ccd0 != 0xffffffffffffffff) &&
       ((cRam0000000101f6ccd8 != '\0' && (uRam0000000101f6ccd0 < *(ulonglong *)(lVar1 + 0x38))))) {
      lVar5 = uRam0000000101f6ccd0 * 0xc0 + *(longlong *)(lVar1 + 0x30);
      FUN_10033b2e0(lVar1,uRam0000000101f6ccd0,lVar5,0);
      uVar2 = *(ulonglong *)(lVar5 + 0x20);
      uStack_58 = uRam0000000101f6ccd0;
      if (uVar2 != 0) {
        lVar6 = 0;
        lVar3 = 0;
        do {
          if (lVar3 != 0) break;
          uStack_50 = uVar4;
          lVar3 = FUN_10033b5c0(lVar1,&uStack_58,*(longlong *)(lVar5 + 0x18) + lVar6,&puStack_48);
          uVar4 = uVar4 + 1;
          lVar6 = lVar6 + 9;
        } while (uVar4 < uVar2);
      }
    }
  }
  if (param_1 != (undefined4 *)0x0) {
    *param_1 = (undefined4)uStack_40;
    param_1[1] = uStack_40._4_4_;
    param_1[2] = (undefined4)uStack_38;
    param_1[3] = uStack_38._4_4_;
  }
  if ((uStack_40 == 0xffffffffffffffff) && (uStack_38 != 0)) {
    uStack_40 = 0xffffffffffffff02;
  }
  else {
    uStack_40 = uStack_40 & 0xffffffffffffff00;
  }
  return uStack_40;
}

