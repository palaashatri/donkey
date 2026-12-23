// requested: is_valid_typename
// resolved: is_valid_typename @ 100097e50


ulonglong is_valid_typename(longlong param_1)

{
  longlong lVar1;
  int iVar2;
  uint uVar3;
  ulonglong in_RAX;
  longlong lVar4;
  longlong lVar5;
  ulonglong uVar6;
  code *pcVar7;
  undefined8 *puVar8;
  bool bVar9;
  longlong lStack_58;
  ulonglong uStack_50;
  undefined8 uStack_48;
  longlong lStack_40;
  uint uStack_38;
  int iStack_34;
  undefined8 uStack_30;
  undefined8 uStack_28;
  
                    /* 0x97e50  1036  is_valid_typename */
  lVar1 = lRam0000000101fddb40;
  if (param_1 == 0) {
    return in_RAX & 0xffffffffffffff00;
  }
  lStack_40 = lRam0000000101fddb40;
  uStack_30 = 0;
  uStack_28 = 0;
  iStack_34 = 8;
  uStack_38 = 0x100;
  lStack_58 = 0;
  uStack_50 = 0;
  uStack_48 = 0;
  lVar4 = func_0x0001015f0e20();
  uVar6 = lVar4 + 1;
  lVar5 = 0;
  if (uVar6 != 0) {
    lVar5 = qvector_reserve(&lStack_58,0,uVar6,1);
    lStack_58 = lVar5;
  }
  uStack_50 = uVar6;
  func_0x0001015f0dc6(lVar5,param_1,lVar4);
  *(undefined1 *)(lStack_58 + lVar4) = 0;
  if (1 < uStack_50) {
    uVar6 = uStack_50 - 1;
    if (uStack_50 == 0) {
      uVar6 = 0;
    }
    if ((uVar6 < 0x7fff) || ((iStack_34 != 2 && (iStack_34 != 8)))) {
      if (((uStack_38 & 0x80000) != 0) || ((iVar2 = getinf(99), iVar2 == 0xb0 || (iVar2 == 0x100))))
      {
        FUN_10002c530(&lStack_58,&UNK_101993e08,&UNK_101993e00);
        FUN_10002c530(&lStack_58,&UNK_10198f64c,&UNK_101993e10);
        FUN_10002c530(&lStack_58,&UNK_101993e24,&UNK_101993e18);
        FUN_10002c530(&lStack_58,&UNK_101990814,&UNK_101993e28);
        FUN_10002c530(&lStack_58,&UNK_101993e34,&UNK_101993e30);
        FUN_10002c530(&lStack_58,&UNK_10198fc08,&UNK_101993e30);
        FUN_10002c530(&lStack_58,&UNK_101993e38,&UNK_101993e30);
        FUN_10002c530(&lStack_58,&UNK_101993e3c,&UNK_101993e30);
        FUN_10002c530(&lStack_58,&UNK_101993e40,&UNK_101993e30);
        FUN_10002c530(&lStack_58,&UNK_101993e44,&UNK_10198f588);
        FUN_10002c530(&lStack_58,&UNK_101993e48,&UNK_101993e30);
        puVar8 = (undefined8 *)&UNK_101993da8;
        do {
          FUN_10002c530(&lStack_58,*puVar8,&UNK_10198f3cf);
          puVar8 = puVar8 + 1;
        } while (puVar8 != (undefined8 *)&UNK_101993de0);
        if (uStack_50 < 2) goto code_r0x0001000980d1;
      }
      pcVar7 = FUN_100095e60;
      if (iStack_34 == 8) {
        pcVar7 = FUN_100096880;
      }
      iVar2 = FUN_100096030(&lStack_58,pcVar7,&lStack_40,uStack_38 >> 10 & 1);
      bVar9 = iVar2 == 0;
      if (iVar2 != 0) goto code_r0x0001000980d3;
      if (iStack_34 == 6) {
        if ((*(byte *)(lVar1 + 0x388) & 8) == 0) {
          uVar3 = str2reg(lStack_58);
          bVar9 = 0x7fffffff < uVar3;
        }
        goto code_r0x0001000980d3;
      }
      if (iStack_34 != 8) goto code_r0x0001000980d3;
      bVar9 = (int)uStack_30 == 0;
      if ((uStack_28._4_4_ == 0) || ((int)uStack_28 == 2)) goto code_r0x0001000980d3;
    }
  }
code_r0x0001000980d1:
  bVar9 = false;
code_r0x0001000980d3:
  if (lStack_58 != 0) {
    uStack_50 = 0;
    func_0x0001003afc60();
  }
  return (ulonglong)bVar9;
}

