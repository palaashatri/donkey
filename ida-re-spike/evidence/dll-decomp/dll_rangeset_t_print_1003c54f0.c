// requested: rangeset_t_print
// resolved: rangeset_t_print @ 1003c54f0


longlong rangeset_t_print(longlong *param_1,undefined1 *param_2,longlong param_3)

{
  undefined1 *puVar1;
  code *pcVar2;
  int iVar3;
  undefined8 *puVar4;
  longlong lVar5;
  undefined1 *puVar6;
  undefined8 uVar7;
  undefined8 *puVar8;
  undefined8 uVar9;
  undefined *puVar10;
  undefined *puVar11;
  undefined1 auStackX_8 [8];
  longlong alStack_58 [6];
  
                    /* 0x3c54f0  1486  rangeset_t_print */
  puVar1 = param_2 + param_3;
  puVar4 = (undefined8 *)*param_1;
  puVar6 = param_2;
  if (puVar4 != puVar4 + param_1[1] * 2) {
    puVar8 = puVar4;
    do {
      if (puVar8 != puVar4) {
        if (puVar1 <= puVar6) {
          if (under_debugger == '\0') {
            interr(0x206);
            pcVar2 = (code *)swi(3);
            lVar5 = (*pcVar2)();
            return lVar5;
          }
          pcVar2 = (code *)swi(3);
          lVar5 = (*pcVar2)();
          return lVar5;
        }
        *puVar6 = 0x2c;
        puVar6 = puVar6 + 1;
        if (puVar1 <= puVar6) {
          puVar6 = puVar1 + -1;
          *puVar6 = 0;
        }
      }
      auStackX_8[0] = 0;
      if (puVar8 == (undefined8 *)0x0) {
        uVar7 = 0xffffffffffffffff;
        uVar9 = 0xffffffffffffffff;
      }
      else {
        uVar7 = *puVar8;
        uVar9 = puVar8[1];
      }
      puVar4 = (undefined8 *)FUN_1003c3a90(auStackX_8,alStack_58 + 3,uVar9);
      puVar11 = &UNK_10198c24b;
      if (puVar4[1] != 0) {
        puVar11 = (undefined *)*puVar4;
      }
      puVar4 = (undefined8 *)FUN_1003c3a90(auStackX_8,alStack_58,uVar7);
      puVar10 = &UNK_10198c24b;
      if (puVar4[1] != 0) {
        puVar10 = (undefined *)*puVar4;
      }
      iVar3 = qsnprintf(puVar6,(longlong)puVar1 - (longlong)puVar6,&UNK_1019b7864,puVar10,puVar11);
      if (alStack_58[0] != 0) {
        alStack_58[1] = 0;
        qfree();
        alStack_58[0] = 0;
        alStack_58[2] = 0;
      }
      if (alStack_58[3] != 0) {
        alStack_58[4] = 0;
        qfree();
        alStack_58[3] = 0;
        alStack_58[5] = 0;
      }
      puVar6 = puVar6 + iVar3;
      puVar8 = puVar8 + 2;
      puVar4 = (undefined8 *)*param_1;
    } while (puVar8 != puVar4 + param_1[1] * 2);
  }
  if (puVar6 < puVar1) {
    *puVar6 = 0;
    return (longlong)puVar6 - (longlong)param_2;
  }
  if (under_debugger == '\0') {
    interr(0x207);
    pcVar2 = (code *)swi(3);
    lVar5 = (*pcVar2)();
    return lVar5;
  }
  pcVar2 = (code *)swi(3);
  lVar5 = (*pcVar2)();
  return lVar5;
}

