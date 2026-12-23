// requested: prev_not_tail
// resolved: prev_not_tail @ 10007e590


ulonglong prev_not_tail(ulonglong param_1)

{
  undefined8 *puVar1;
  longlong *plVar2;
  longlong lVar3;
  code *pcVar4;
  longlong *plVar5;
  char cVar6;
  ulonglong uVar7;
  longlong *plVar8;
  longlong lVar9;
  ulonglong uVar10;
  ulonglong uVar11;
  
                    /* 0x7e590  1304  prev_not_tail */
  lVar3 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  uVar11 = 0x100000000;
  if (*(int *)(*(longlong *)(lVar3 + 0x18) + 0x18) == 8) {
    uVar11 = 0xffffffffffffffff;
  }
  uVar10 = 0xffffffffffffffff;
  if (param_1 != uVar11) {
    uVar10 = param_1;
  }
code_r0x0001000751c0:
  uVar11 = 0x100000000;
  if (*(int *)(*(longlong *)(lVar3 + 0x18) + 0x18) == 8) {
    uVar11 = 0xffffffffffffffff;
  }
  if (uVar10 == uVar11) {
    uVar10 = 0xffffffffffffffff;
  }
  uVar11 = 0xffffffffffffffff;
  cVar6 = func_0x0001000c07f0(lVar3);
  if (cVar6 == '\0') {
code_r0x0001000751ff:
    uVar10 = rangeset_t_prev_addr(lVar3 + 0x330,uVar10);
    if (uVar11 == 0xffffffffffffffff) goto code_r0x00010007522a;
    if (uVar10 != 0xffffffffffffffff) {
      if (uVar11 < uVar10) {
        uVar11 = uVar10;
      }
      goto code_r0x000100075227;
    }
  }
  else {
    uVar11 = FUN_1000bf1b0(lVar3,uVar10);
    if (uVar11 != uVar10 - 1) goto code_r0x0001000751ff;
code_r0x000100075227:
    uVar10 = uVar11;
code_r0x00010007522a:
    uVar11 = uVar10;
    if (uVar11 == 0xffffffffffffffff) {
      return 0xffffffffffffffff;
    }
  }
  uVar7 = FUN_10006d8f0(lVar3,uVar11,4);
  if (((uint)uVar7 & 0x600) != 0x200) {
    return uVar11;
  }
  if (0xfffffffffffffffd < *(ulonglong *)(lVar3 + 0x328)) {
    lVar9 = 0x2f8;
    if (*(ulonglong *)(lVar3 + 0x328) != 0xffffffffffffffff) {
      lVar9 = 0x2e8;
    }
    puVar1 = (undefined8 *)(lVar9 + lVar3);
    if (puVar1 != (undefined8 *)0x0) goto code_r0x0001000752b1;
  }
  uVar10 = uVar11;
  if ((uVar11 & 1) != 0) {
    if ((uVar7 >> 0x14 & 0xfff) == 0) {
      return uVar11;
    }
    uVar10 = (ulonglong)((uint)(uVar7 >> 0x14) & 0xfff);
    if (uVar11 < uVar10) {
      return uVar11;
    }
    uVar10 = (uVar11 - uVar10) + 1;
  }
  goto code_r0x0001000751c0;
code_r0x0001000752b1:
  plVar8 = *(longlong **)(lVar3 + 0x308);
  if (*(ulonglong *)(lVar3 + 800) == uVar11) goto code_r0x00010007532d;
  do {
    if (plVar8 == *(longlong **)*puVar1) break;
    if (*(char *)((longlong)plVar8 + 0x19) == '\0') {
      plVar2 = (longlong *)*plVar8;
      if (*(char *)((longlong)plVar2 + 0x19) == '\0') {
        cVar6 = *(char *)(plVar2[2] + 0x19);
        plVar8 = plVar2;
        plVar2 = (longlong *)plVar2[2];
        while (cVar6 == '\0') {
          cVar6 = *(char *)(plVar2[2] + 0x19);
          plVar8 = plVar2;
          plVar2 = (longlong *)plVar2[2];
        }
      }
      else {
        cVar6 = *(char *)(plVar8[1] + 0x19);
        plVar2 = (longlong *)plVar8[1];
        while ((plVar5 = plVar2, cVar6 == '\0' && (plVar8 == (longlong *)*plVar5))) {
          cVar6 = *(char *)(plVar5[1] + 0x19);
          plVar2 = (longlong *)plVar5[1];
          plVar8 = plVar5;
        }
        if (*(char *)((longlong)plVar8 + 0x19) == '\0') {
          plVar8 = plVar5;
        }
      }
    }
    else {
      plVar8 = (longlong *)plVar8[2];
    }
code_r0x00010007532d:
    if (plVar8[5] != 0) {
      if (plVar8 != (longlong *)*puVar1) {
        return plVar8[4];
      }
      break;
    }
  } while ((*(uint *)(plVar8 + 6) & 0x600) == 0x200);
  if (under_debugger == '\0') {
    interr(0x49);
    pcVar4 = (code *)swi(3);
    uVar11 = (*pcVar4)();
    return uVar11;
  }
  pcVar4 = (code *)swi(3);
  uVar11 = (*pcVar4)();
  return uVar11;
}

