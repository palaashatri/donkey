// requested: filter_tlc
// resolved: filter_tlc @ 100126a90


undefined8 filter_tlc(longlong *param_1,code *param_2)

{
  uint *puVar1;
  longlong lVar2;
  int iVar3;
  int iVar4;
  uint uVar5;
  undefined8 uVar6;
  longlong lVar7;
  ulonglong uVar8;
  uint *puVar9;
  uint uVar10;
  undefined4 auStackX_8 [2];
  uint *puStack_58;
  longlong lStack_50;
  ulonglong uStack_48;
  
                    /* 0x126a90  432  filter_tlc */
  iVar3 = (**(code **)(*param_1 + 0x18))();
  uVar8 = 0;
  puStack_58 = (uint *)0x0;
  lStack_50 = 0;
  uStack_48 = 0;
  if (iVar3 != 0) {
    puStack_58 = (uint *)qvector_reserve(&puStack_58,0,(longlong)iVar3,4);
    do {
      if (param_1[2] == 0) {
        iVar4 = (**(code **)(*param_1 + 0x18))(param_1);
        if ((ulonglong)(longlong)iVar4 <= uVar8) goto code_r0x000100126b22;
        uVar10 = (int)uVar8 + 1;
      }
      else if (uVar8 < (ulonglong)param_1[2]) {
        uVar10 = *(uint *)(param_1[1] + uVar8 * 4);
      }
      else {
code_r0x000100126b22:
        uVar10 = 0;
      }
      uVar6 = FUN_100123470(*(undefined8 *)(lRam0000000101fddb40 + 0x658),param_1);
      lVar7 = FUN_1001232c0(uVar6,param_1,uVar10,1);
      if (((lVar7 != 0) && (*(int *)(lVar7 + 0x60) == 0)) &&
         ((param_2 == (code *)0x0 || (iVar4 = (*param_2)(uVar10,lVar7 + 0x58), iVar4 != 0)))) {
        if (uStack_48 < lStack_50 + 1U) {
          puStack_58 = (uint *)qvector_reserve(&puStack_58,puStack_58,lStack_50 + 1U,4);
          puStack_58[lStack_50] = uVar10;
          lStack_50 = lStack_50 + 1;
        }
        else {
          puStack_58[lStack_50] = uVar10;
          lStack_50 = lStack_50 + 1;
        }
      }
      uVar8 = uVar8 + 1;
    } while (uVar8 < (ulonglong)(longlong)iVar3);
  }
  uVar8 = uStack_48;
  lVar2 = lStack_50;
  puVar9 = puStack_58;
  lVar7 = param_1[2];
  if ((lStack_50 == lVar7) && (iVar3 = func_0x0001015f0dde(puStack_58,param_1[1]), iVar3 == 0)) {
    uVar6 = 0;
  }
  else {
    param_1[5] = 0;
    puStack_58 = (uint *)param_1[1];
    uStack_48 = param_1[3];
    param_1[1] = (longlong)puVar9;
    param_1[2] = lVar2;
    param_1[3] = uVar8;
    if (lVar2 != 0) {
      puVar1 = puVar9 + lVar2;
      uVar10 = 0;
      for (; puVar9 != puVar1; puVar9 = puVar9 + 1) {
        uVar5 = *puVar9;
        if (*puVar9 <= uVar10) {
          uVar5 = uVar10;
        }
        uVar10 = uVar5;
      }
      auStackX_8[0] = 0xffffffff;
      lStack_50 = lVar7;
      FUN_100125bf0(param_1 + 4,uVar10 + 1,auStackX_8);
      uVar8 = 0;
      if (param_1[2] != 0) {
        do {
          *(int *)(param_1[4] + (ulonglong)*(uint *)(param_1[1] + uVar8 * 4) * 4) = (int)uVar8;
          uVar8 = uVar8 + 1;
        } while (uVar8 < (ulonglong)param_1[2]);
      }
    }
    uVar6 = 1;
    puVar9 = puStack_58;
  }
  if (puVar9 != (uint *)0x0) {
    lStack_50 = 0;
    func_0x0001003afc60(puVar9);
  }
  return uVar6;
}

