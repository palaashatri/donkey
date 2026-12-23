// requested: append_cmt
// resolved: append_cmt @ 1001e6d40


undefined1 append_cmt(undefined8 param_1,char *param_2,undefined1 param_3)

{
  longlong lVar1;
  ulonglong uVar2;
  undefined1 uVar3;
  int iVar4;
  ulonglong uVar5;
  undefined *puVar6;
  longlong lVar7;
  ulonglong uVar8;
  ulonglong uVar9;
  longlong lVar10;
  longlong lStackX_20;
  undefined *puStack_58;
  ulonglong uStack_50;
  ulonglong uStack_48;
  
                    /* 0x1e6d40  45  append_cmt */
  if ((param_2 == (char *)0x0) || (*param_2 == '\0')) {
    return 1;
  }
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  puStack_58 = (undefined *)0x0;
  uStack_50 = 0;
  uStack_48 = 0;
  FUN_10006db90(lVar1,&puStack_58,&lStackX_20,param_1,param_3);
  uVar5 = func_0x0001015f0e20(param_2);
  uVar2 = uStack_50;
  puVar6 = puStack_58;
  uVar9 = uStack_50 - 1;
  uVar8 = uVar9;
  if (uStack_50 == 0) {
    uVar8 = 0;
  }
  if ((uVar8 < uVar5) ||
     (iVar4 = func_0x0001015f0e32(puStack_58 + (uStack_50 - uVar5),param_2), iVar4 != 0)) {
    uVar8 = uVar2;
    if (1 < uVar2) {
      uVar8 = uVar2 + 1;
      if (uStack_48 < uVar8) {
        puVar6 = (undefined *)qvector_reserve(&puStack_58,puVar6,uVar8,1);
        puStack_58 = puVar6;
      }
      puVar6[uVar9] = 10;
      puStack_58[uVar2] = 0;
      puVar6 = puStack_58;
      uStack_50 = uVar8;
    }
    lVar7 = func_0x0001015f0e20(param_2);
    lVar10 = uVar8 - 1;
    if (uVar8 == 0) {
      lVar10 = 0;
    }
    uVar9 = lVar7 + 1 + lVar10;
    if (uStack_48 < uVar9) {
      puVar6 = (undefined *)qvector_reserve(&puStack_58,puVar6,uVar9,1);
      puStack_58 = puVar6;
    }
    puVar6[lVar7 + lVar10] = 0;
    uStack_50 = uVar9;
    func_0x0001015f0dc6(puStack_58 + lVar10,param_2,lVar7);
    puVar6 = &UNK_10198c24b;
    if (uStack_50 != 0) {
      puVar6 = puStack_58;
    }
    if (lStackX_20 == 0) {
      uVar3 = FUN_100076dd0(lVar1,param_1,puVar6,param_3);
    }
    else {
      uVar3 = FUN_10013dda0(lVar1 + 0x588);
    }
    puVar6 = puStack_58;
  }
  else {
    uVar3 = 1;
  }
  if (puVar6 != (undefined *)0x0) {
    uStack_50 = 0;
    func_0x0001003afc60(puVar6);
  }
  return uVar3;
}

