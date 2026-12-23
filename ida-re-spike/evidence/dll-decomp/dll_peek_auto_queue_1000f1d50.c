// requested: peek_auto_queue
// resolved: peek_auto_queue @ 1000f1d50


ulonglong peek_auto_queue(ulonglong param_1,int param_2)

{
  longlong lVar1;
  undefined8 *puVar2;
  code *pcVar3;
  int *piVar4;
  undefined8 *puVar5;
  undefined8 *puVar6;
  ulonglong uVar7;
  uint uVar8;
  undefined8 *puVar9;
  
                    /* 0xf1d50  1291  peek_auto_queue */
  uVar8 = 0;
  lVar1 = *(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x5e0);
  piVar4 = (int *)&UNK_1019972e0;
  while (*piVar4 != param_2) {
    uVar8 = uVar8 + 1;
    piVar4 = piVar4 + 1;
    if (0x101997317 < (longlong)piVar4) {
      if (under_debugger == '\0') {
        interr(0x2c);
        pcVar3 = (code *)swi(3);
        uVar7 = (*pcVar3)();
        return uVar7;
      }
      pcVar3 = (code *)swi(3);
      uVar7 = (*pcVar3)();
      return uVar7;
    }
  }
  if ((*(uint *)(lVar1 + 0x74) >> (uVar8 & 0x1f) & 1) == 0) {
    puVar2 = *(undefined8 **)(lVar1 + ((longlong)(int)uVar8 + 2) * 0x48);
    puVar5 = (undefined8 *)puVar2[1];
    puVar9 = puVar2;
    if (*(char *)((longlong)puVar2[1] + 0x19) == '\0') {
      do {
        if (param_1 < (ulonglong)puVar5[4]) {
          puVar6 = (undefined8 *)*puVar5;
          puVar9 = puVar5;
        }
        else {
          puVar6 = (undefined8 *)puVar5[2];
        }
        puVar5 = puVar6;
      } while (*(char *)((longlong)puVar6 + 0x19) == '\0');
      if (puVar9 != puVar2) {
        uVar7 = puVar9[5] - 1;
        if (puVar9[5] - 1 < param_1) {
          uVar7 = param_1;
        }
        if (uVar7 != 0xffffffffffffffff) {
          return uVar7;
        }
      }
    }
  }
  return 0xffffffffffffffff;
}

