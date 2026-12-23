// requested: qmake_full_path
// resolved: qmake_full_path @ 1003b4d00


undefined8 qmake_full_path(undefined8 param_1,ulonglong param_2,undefined8 param_3)

{
  code *pcVar1;
  bool bVar2;
  char cVar3;
  uint uVar4;
  ulonglong uVar5;
  undefined8 uVar6;
  longlong lVar7;
  int iVar8;
  undefined *puVar9;
  undefined2 *puVar10;
  undefined *puStack_68;
  ulonglong uStack_60;
  undefined8 uStack_58;
  undefined *puStack_50;
  longlong lStack_48;
  undefined8 uStack_40;
  longlong lStack_38;
  ulonglong uStack_30;
  
                    /* 0x3b4d00  1392  qmake_full_path */
  if ((longlong)param_2 < 0) {
    if (under_debugger == '\0') {
      interr(0x4c9);
      pcVar1 = (code *)swi(3);
      uVar6 = (*pcVar1)();
      return uVar6;
    }
    pcVar1 = (code *)swi(3);
    uVar6 = (*pcVar1)();
    return uVar6;
  }
  FUN_1003b6d70(&lStack_38,param_3);
  puStack_68 = (undefined *)0x0;
  uStack_60 = 0;
  uStack_58 = 0;
  uVar5 = param_2 + 2;
  if (uVar5 != 0) {
    puStack_68 = (undefined *)qvector_reserve(&puStack_68,0,uVar5,2);
    if (uStack_60 < uVar5) {
      puVar10 = (undefined2 *)(puStack_68 + uStack_60 * 2);
      for (lVar7 = uVar5 - uStack_60; lVar7 != 0; lVar7 = lVar7 + -1) {
        *puVar10 = 0;
        puVar10 = puVar10 + 1;
      }
    }
    uStack_60 = uVar5;
  }
  *(undefined2 *)(puStack_68 + param_2 * 2 + 2) = 0;
  if (1 < uStack_30) {
    iVar8 = (int)uStack_60 + -1;
    if (uStack_60 == 0) {
      iVar8 = 0;
    }
    uVar4 = GetFullPathNameW(lStack_38,iVar8,puStack_68,0);
    if ((uVar4 != 0) && (uVar4 < param_2)) {
      puStack_50 = (undefined *)0x0;
      lStack_48 = 0;
      uStack_40 = 0;
      puVar9 = &UNK_1019c0b80;
      if (uStack_60 != 0) {
        puVar9 = puStack_68;
      }
      cVar3 = utf16_utf8(&puStack_50,puVar9,uVar4);
      if (cVar3 == '\0') {
code_r0x0001003b4e33:
        bVar2 = false;
      }
      else {
        uVar5 = lStack_48 - 1;
        if (lStack_48 == 0) {
          uVar5 = 0;
        }
        if (param_2 <= uVar5) goto code_r0x0001003b4e33;
        bVar2 = true;
        puVar9 = &UNK_10198c24b;
        if (lStack_48 != 0) {
          puVar9 = puStack_50;
        }
        qustrncpy(param_1,puVar9,param_2);
      }
      if (puStack_50 != (undefined *)0x0) {
        lStack_48 = 0;
        qfree();
      }
      if (bVar2) goto code_r0x0001003b4e5d;
    }
  }
  qustrncpy(param_1,param_3,param_2);
code_r0x0001003b4e5d:
  if (puStack_68 != (undefined *)0x0) {
    uStack_60 = 0;
    qfree();
    puStack_68 = (undefined *)0x0;
    uStack_58 = 0;
  }
  if (lStack_38 != 0) {
    uStack_30 = 0;
    qfree();
  }
  return param_1;
}

