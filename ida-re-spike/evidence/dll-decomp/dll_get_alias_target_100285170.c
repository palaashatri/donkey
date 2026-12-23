// requested: get_alias_target
// resolved: get_alias_target @ 100285170


ulonglong get_alias_target(longlong param_1,uint param_2)

{
  uint uVar1;
  int iVar2;
  uint uVar3;
  longlong lVar4;
  code *pcVar5;
  uint uVar6;
  longlong lVar7;
  longlong lVar8;
  int *piVar9;
  ulonglong uVar10;
  
                    /* 0x285170  529  get_alias_target */
  uVar10 = (ulonglong)param_2;
  if (param_2 != 0) {
    if (param_1 == 0) {
      param_1 = *(longlong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 8);
    }
    lVar4 = *(longlong *)(param_1 + 0x40);
    if (((lVar4 != 0) && ((*(byte *)(lVar4 + 8) & 2) != 0)) &&
       (uVar1 = *(uint *)(lVar4 + 0x30), param_2 < uVar1)) {
      lVar7 = *(longlong *)(lVar4 + 0x28);
      if (lVar7 == 0) {
        if (uVar1 != 0) {
          uVar6 = uVar1 + 0x3f & 0xffffffc0;
          if (uVar6 < uVar1) {
            func_0x0001003afc60(0);
            *(undefined8 *)(lVar4 + 0x28) = 0;
            goto code_r0x00010027c233;
          }
          lVar7 = qcalloc(uVar6,4);
          if (lVar7 == 0) {
            FUN_1000743d0(&UNK_1019b3968);
            pcVar5 = (code *)swi(3);
            uVar10 = (*pcVar5)();
            return uVar10;
          }
          *(longlong *)(lVar4 + 0x28) = lVar7;
          func_0x0001015f0dcc(lVar7,0xffffffff,(ulonglong)uVar1 << 2);
        }
        piVar9 = *(int **)(lVar4 + 0x20);
        uVar6 = 0;
        if (*(int *)(lVar4 + 0xc) != 0) {
          do {
            if (*piVar9 != 0x7ffffffe) {
              iVar2 = *(int *)(lVar4 + 0x20);
              lVar8 = func_0x0001015f0dd2(piVar9 + 1,0);
              uVar3 = *(uint *)(lVar8 + 1);
              if (uVar3 != 0) {
                if (uVar1 <= uVar3) {
                  if (under_debugger == '\0') {
                    interr(0x62);
                    pcVar5 = (code *)swi(3);
                    uVar10 = (*pcVar5)();
                    return uVar10;
                  }
                  pcVar5 = (code *)swi(3);
                  uVar10 = (*pcVar5)();
                  return uVar10;
                }
                *(int *)(lVar7 + (ulonglong)uVar3 * 4) = (int)piVar9 - iVar2;
                piVar9 = (int *)FUN_10027f740(piVar9);
              }
            }
            uVar6 = uVar6 + 1;
          } while (uVar6 < *(uint *)(lVar4 + 0xc));
        }
      }
code_r0x00010027c233:
      uVar6 = *(uint *)(lVar7 + uVar10 * 4);
      while( true ) {
        if ((uVar6 == 0xffffffff) || (-1 < (int)uVar6)) {
          return uVar10;
        }
        uVar10 = (ulonglong)(uVar6 & 0x7fffffff);
        if (((uVar6 & 0x7fffffff) == 0) || (uVar1 <= (uVar6 & 0x7fffffff))) break;
        uVar6 = *(uint *)(lVar7 + uVar10 * 4);
      }
      if (under_debugger == '\0') {
        interr(0x90);
        pcVar5 = (code *)swi(3);
        uVar10 = (*pcVar5)();
        return uVar10;
      }
      pcVar5 = (code *)swi(3);
      uVar10 = (*pcVar5)();
      return uVar10;
    }
  }
  return 0;
}

