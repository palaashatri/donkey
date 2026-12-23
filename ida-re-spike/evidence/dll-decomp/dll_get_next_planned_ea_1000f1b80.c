// requested: get_next_planned_ea
// resolved: get_next_planned_ea @ 1000f1b80


ulonglong get_next_planned_ea(longlong param_1)

{
  longlong lVar1;
  undefined8 *puVar2;
  code *pcVar3;
  int *piVar4;
  undefined8 *puVar5;
  undefined8 *puVar6;
  ulonglong uVar7;
  ulonglong uVar8;
  uint uVar9;
  undefined8 *puVar10;
  
                    /* 0xf1b80  713  get_next_planned_ea */
  if (param_1 == -1) {
    return 0xffffffffffffffff;
  }
  uVar8 = param_1 + 1;
  uVar9 = 0;
  lVar1 = *(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x5e0);
  piVar4 = (int *)&UNK_1019972e0;
  while (*piVar4 != 0x14) {
    uVar9 = uVar9 + 1;
    piVar4 = piVar4 + 1;
    if (0x101997317 < (longlong)piVar4) {
      if (under_debugger == '\0') {
        interr(0x2c);
        pcVar3 = (code *)swi(3);
        uVar8 = (*pcVar3)();
        return uVar8;
      }
      pcVar3 = (code *)swi(3);
      uVar8 = (*pcVar3)();
      return uVar8;
    }
  }
  if ((*(uint *)(lVar1 + 0x74) >> (uVar9 & 0x1f) & 1) == 0) {
    puVar2 = *(undefined8 **)(lVar1 + ((longlong)(int)uVar9 + 2) * 0x48);
    puVar5 = (undefined8 *)puVar2[1];
    puVar10 = puVar2;
    if (*(char *)((longlong)puVar2[1] + 0x19) == '\0') {
      do {
        if (uVar8 < (ulonglong)puVar5[4]) {
          puVar6 = (undefined8 *)*puVar5;
          puVar10 = puVar5;
        }
        else {
          puVar6 = (undefined8 *)puVar5[2];
        }
        puVar5 = puVar6;
      } while (*(char *)((longlong)puVar6 + 0x19) == '\0');
      if (puVar10 != puVar2) {
        uVar7 = puVar10[5] - 1;
        if (puVar10[5] - 1 < uVar8) {
          uVar7 = uVar8;
        }
        if (uVar7 != 0xffffffffffffffff) {
          return uVar7;
        }
      }
    }
  }
  return 0xffffffffffffffff;
}

