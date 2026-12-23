// requested: dirtree_rename
// resolved: dirtree_rename @ 10033c0a0


char dirtree_rename(longlong *param_1,undefined8 param_2,undefined8 param_3)

{
  code *pcVar1;
  undefined8 uVar2;
  char cVar3;
  char cVar4;
  int iVar5;
  longlong lVar6;
  longlong lVar7;
  undefined *puVar8;
  longlong lVar9;
  longlong lVar10;
  undefined *puVar11;
  undefined8 uVar12;
  undefined8 uStackX_10;
  undefined8 uStackX_18;
  undefined8 uStackX_20;
  longlong lStack_b8;
  char cStack_b0;
  longlong lStack_a8;
  char cStack_a0;
  longlong lStack_98;
  char cStack_90;
  undefined *puStack_88;
  longlong lStack_80;
  undefined8 uStack_78;
  longlong lStack_70;
  longlong lStack_68;
  undefined8 uStack_60;
  undefined *puStack_58;
  longlong lStack_50;
  undefined8 uStack_40;
  
  lStack_b8 = -1;
  cStack_b0 = 0;
  uStackX_10 = param_2;
  uStackX_18 = param_3;
  uStackX_20 = param_3;
  uStack_40 = param_2;
  lVar6 = FUN_1003394f0(param_1,&uStackX_10);
  uVar2 = uStackX_10;
  if (lVar6 == -1) {
    return '\x05';
  }
  FUN_1003366c0(param_1,&lStack_a8,lVar6,uStackX_10);
  cVar3 = cStack_a0;
  if (lStack_a8 == -1) {
    return (cStack_a0 == '\0') + '\x02';
  }
  lStack_b8 = lStack_a8;
  cStack_b0 = cStack_a0;
  lVar7 = FUN_1003394f0(param_1,&uStackX_18);
  uVar12 = uStackX_18;
  if (lVar7 == -1) {
    return '\x05';
  }
  FUN_1003366c0(param_1,&lStack_98,lVar7,uStackX_18);
  lVar9 = lStack_b8;
  if (lStack_98 != -1) {
    if (cStack_90 == '\0') {
      if (lVar6 != lVar7) {
        return '\x01';
      }
    }
    else {
      lVar7 = lStack_98;
      uVar12 = uVar2;
    }
    if ((cVar3 != '\0') && (cVar3 = FUN_10033a670(param_1,lStack_b8,lVar7), cVar3 != '\0')) {
      return '\a';
    }
  }
  FUN_1003397b0(&puStack_58,uVar2);
  FUN_1003397b0(&puStack_88,uVar12);
  if (lVar6 != lVar7) {
    puVar8 = &UNK_10198c24b;
    if (lStack_80 != 0) {
      puVar8 = puStack_88;
    }
    cVar3 = FUN_100338b70(param_1,lVar6,lVar7,&lStack_b8,puVar8,0xffffffffffffffff);
    if (cVar3 != '\0') {
      if (puStack_88 != (undefined *)0x0) {
        lStack_80 = 0;
        func_0x0001003afc60();
        puStack_88 = (undefined *)0x0;
        uStack_78 = 0;
      }
      if (puStack_58 == (undefined *)0x0) {
        return cVar3;
      }
      lStack_50 = 0;
      func_0x0001003afc60();
      return cVar3;
    }
  }
  uStackX_10 = CONCAT71(uStackX_10._1_7_,lStack_80 == 0);
  puVar8 = &UNK_10198c24b;
  if (lStack_80 != 0) {
    puVar8 = puStack_88;
  }
  puVar11 = &UNK_10198c24b;
  if (lStack_50 != 0) {
    puVar11 = puStack_58;
  }
  iVar5 = func_0x0001015f0e32(puVar11,puVar8);
  if (iVar5 == 0) {
code_r0x000100339bb7:
    cVar3 = '\0';
    FUN_10006c370(0x44,param_1[4],uStack_40,uStackX_20);
    FUN_100336330(param_1,0x44,uStack_40,uStackX_20);
  }
  else {
    puVar8 = &UNK_10198c24b;
    if ((char)uStackX_10 == '\0') {
      puVar8 = puStack_88;
    }
    if (cStack_a0 == '\0') {
      cVar4 = (**(code **)(*(longlong *)param_1[5] + 0x20))((longlong *)param_1[5],lVar9,puVar8);
      cVar3 = '\x06';
      if (cVar4 != '\0') goto code_r0x000100339bb7;
    }
    else {
      FUN_1003366c0(param_1,&lStack_98,lVar7,puVar8);
      if ((lStack_98 == -1) || (cStack_90 == '\0')) {
        lVar6 = lVar9 * 0xc0 + param_1[6];
        pcVar1 = *(code **)(*param_1 + 0x50);
        lStack_70 = 0;
        lStack_68 = 0;
        uStack_60 = 0;
        if (puVar8 != (undefined *)0x0) {
          lVar9 = func_0x0001015f0e20(puVar8);
          lVar7 = lVar9 + 1;
          lVar10 = 0;
          if (lVar7 != 0) {
            lVar10 = qvector_reserve(&lStack_70,0,lVar7,1);
            lStack_70 = lVar10;
          }
          lStack_68 = lVar7;
          func_0x0001015f0dc6(lVar10,puVar8,lVar9);
          *(undefined1 *)(lStack_70 + lVar9) = 0;
          lVar9 = lStack_b8;
        }
        (*pcVar1)(param_1,lVar9,lVar6,&lStack_70);
        if (lStack_70 != 0) {
          lStack_68 = 0;
          func_0x0001003afc60();
        }
        if ((puVar8 == (undefined *)0x0) || (lVar7 = func_0x0001015f0e20(puVar8), lVar7 == 0)) {
          *(undefined8 *)(lVar6 + 8) = 0;
        }
        else {
          FUN_10002b4d0(lVar6,puVar8,lVar7);
        }
        *(uint *)(lVar6 + 0xb8) = *(uint *)(lVar6 + 0xb8) | 1;
        goto code_r0x000100339bb7;
      }
      cVar3 = '\x01';
    }
    if (lVar6 != lVar7) {
      puVar8 = &UNK_10198c24b;
      if (lStack_50 != 0) {
        puVar8 = puStack_58;
      }
      cVar4 = FUN_100338b70(param_1,lVar7,lVar6,&lStack_b8,puVar8,0xffffffffffffffff);
      if (cVar4 != '\0') {
        if (under_debugger == '\0') {
          interr(0x6fc);
          pcVar1 = (code *)swi(3);
          cVar3 = (*pcVar1)();
          return cVar3;
        }
        pcVar1 = (code *)swi(3);
        cVar3 = (*pcVar1)();
        return cVar3;
      }
    }
  }
  if (puStack_88 != (undefined *)0x0) {
    lStack_80 = 0;
    func_0x0001003afc60();
    puStack_88 = (undefined *)0x0;
    uStack_78 = 0;
  }
  if (puStack_58 != (undefined *)0x0) {
    lStack_50 = 0;
    func_0x0001003afc60();
  }
  return cVar3;
}

