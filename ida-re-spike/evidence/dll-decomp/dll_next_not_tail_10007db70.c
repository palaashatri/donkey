// requested: next_not_tail
// resolved: next_not_tail @ 10007db70


ulonglong next_not_tail(ulonglong param_1)

{
  undefined8 *puVar1;
  longlong *plVar2;
  longlong lVar3;
  code *pcVar4;
  longlong *plVar5;
  char cVar6;
  uint uVar7;
  ulonglong uVar8;
  longlong *plVar9;
  longlong lVar10;
  ulonglong uVar11;
  bool bVar12;
  bool bVar13;
  
                    /* 0x7db70  1234  next_not_tail */
  lVar3 = *(longlong *)(lRam0000000101fddb40 + 0x668);
code_r0x000100073be0:
  do {
    uVar11 = 0xffffffffffffffff;
    cVar6 = func_0x0001000c07f0(lVar3);
    if ((cVar6 == '\0') || (uVar11 = FUN_1000bf150(lVar3,param_1), uVar11 != param_1 + 1)) {
      uVar8 = rangeset_t_next_addr(lVar3 + 0x330,param_1);
      param_1 = uVar11;
      if (uVar8 < uVar11) {
        param_1 = uVar8;
      }
    }
    else {
      param_1 = uVar11;
    }
    if (param_1 == 0xffffffffffffffff) {
      return 0xffffffffffffffff;
    }
    uVar11 = FUN_10006d8f0(lVar3,param_1,4);
    if (((uint)uVar11 & 0x600) != 0x200) {
      return param_1;
    }
    if (0xfffffffffffffffd < *(ulonglong *)(lVar3 + 0x328)) {
      lVar10 = 0x2f8;
      if (*(ulonglong *)(lVar3 + 0x328) != 0xffffffffffffffff) {
        lVar10 = 0x2e8;
      }
      puVar1 = (undefined8 *)(lVar10 + lVar3);
      if (puVar1 != (undefined8 *)0x0) {
        plVar9 = *(longlong **)(lVar3 + 0x308);
        if (*(ulonglong *)(lVar3 + 800) == param_1) goto code_r0x000100073cfd;
        while( true ) {
          if (plVar9 == *(longlong **)*puVar1) goto code_r0x000100073d8b;
          if (*(char *)((longlong)plVar9 + 0x19) == '\0') {
            plVar2 = (longlong *)*plVar9;
            if (*(char *)((longlong)plVar2 + 0x19) == '\0') {
              cVar6 = *(char *)(plVar2[2] + 0x19);
              plVar9 = plVar2;
              plVar2 = (longlong *)plVar2[2];
              while (cVar6 == '\0') {
                cVar6 = *(char *)(plVar2[2] + 0x19);
                plVar9 = plVar2;
                plVar2 = (longlong *)plVar2[2];
              }
            }
            else {
              cVar6 = *(char *)(plVar9[1] + 0x19);
              plVar2 = (longlong *)plVar9[1];
              while ((plVar5 = plVar2, cVar6 == '\0' && (plVar9 == (longlong *)*plVar5))) {
                cVar6 = *(char *)(plVar5[1] + 0x19);
                plVar2 = (longlong *)plVar5[1];
                plVar9 = plVar5;
              }
              if (*(char *)((longlong)plVar9 + 0x19) == '\0') {
                plVar9 = plVar5;
              }
            }
          }
          else {
            plVar9 = (longlong *)plVar9[2];
          }
code_r0x000100073cfd:
          if (plVar9[5] != 0) break;
          if ((*(uint *)(plVar9 + 6) & 0x600) != 0x200) goto code_r0x000100073d8b;
        }
        if (plVar9 == (longlong *)*puVar1) {
code_r0x000100073d8b:
          if (under_debugger == '\0') {
            interr(0x48);
            pcVar4 = (code *)swi(3);
            uVar11 = (*pcVar4)();
            return uVar11;
          }
          pcVar4 = (code *)swi(3);
          uVar11 = (*pcVar4)();
          return uVar11;
        }
        param_1 = plVar9[4] + -1 + plVar9[5];
        goto code_r0x000100073be0;
      }
    }
    if ((param_1 & 1) == 0) {
      uVar11 = uVar11 >> 0x14;
      uVar7 = (uint)uVar11 & 0xfff;
      if ((uVar11 & 0xfff) == 0) {
        return param_1;
      }
      uVar8 = (ulonglong)uVar7 - 1;
      if ((uVar11 & 0xfff) == 0) {
        uVar11 = 1 - (ulonglong)uVar7;
        bVar12 = uVar11 < param_1;
        bVar13 = uVar11 == param_1;
      }
      else {
        bVar12 = uVar8 < ~param_1;
        bVar13 = uVar8 == ~param_1;
      }
      if (!bVar12 && !bVar13) {
        return param_1;
      }
      param_1 = param_1 + uVar8;
    }
  } while( true );
}

