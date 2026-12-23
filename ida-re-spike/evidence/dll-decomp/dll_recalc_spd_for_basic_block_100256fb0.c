// requested: recalc_spd_for_basic_block
// resolved: recalc_spd_for_basic_block @ 100256fb0


undefined8 recalc_spd_for_basic_block(ulonglong *param_1,ulonglong param_2)

{
  longlong lVar1;
  int iVar2;
  ulonglong *puVar3;
  ulonglong uVar4;
  ulonglong uVar5;
  ulonglong uVar6;
  undefined8 uStackX_8;
  
                    /* 0x256fb0  1509  recalc_spd_for_basic_block */
  if (param_1 == (ulonglong *)0x0) {
    return 0;
  }
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  if ((param_2 < *param_1) &&
     (puVar3 = (ulonglong *)FUN_10013ab00(lVar1 + 0x588), *puVar3 == param_2)) {
    FUN_100255530(lVar1,param_1,param_2);
  }
  uVar4 = FUN_10006dd90(lVar1,param_2);
  uVar6 = 0x100000000;
  if (*(int *)(*(longlong *)(lVar1 + 0x18) + 0x18) == 8) {
    uVar6 = 0xffffffffffffffff;
  }
  if (((uVar4 < uVar6) && (uVar6 = FUN_10006d8f0(lVar1,uVar4,4), ((uint)uVar6 & 0x600) == 0x600)) &&
     ((uVar6 >> 0x10 & 1) != 0)) {
    uVar5 = func_0x00010006c820(lVar1,uVar4);
    if ((uVar5 & 2) == 0) {
      if (((uVar6 >> 0xc & 1) == 0) ||
         (iVar2 = find_sp_value(&uStackX_8,uVar4,0xffffffff), iVar2 != 1)) {
        return 0;
      }
      FUN_100255c70(lVar1,param_1,uVar4,uStackX_8);
    }
  }
  else {
    FUN_100255470(lVar1,param_1,param_2);
  }
  return 1;
}

