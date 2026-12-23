// requested: set_type_alias
// resolved: set_type_alias @ 100285bf0


undefined8 set_type_alias(longlong param_1,uint param_2,undefined4 param_3)

{
  uint *puVar1;
  uint uVar2;
  uint uVar3;
  longlong lVar4;
  undefined8 *puVar5;
  code *pcVar6;
  uint uVar7;
  uint uVar8;
  longlong lVar9;
  longlong lVar10;
  int *piVar11;
  undefined8 uVar12;
  ulonglong uVar13;
  int iVar14;
  undefined4 uVar15;
  undefined8 in_stack_ffffffffffffffb8;
  
                    /* 0x285bf0  1698  set_type_alias */
  uVar13 = (ulonglong)param_2;
  puVar5 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  if (param_1 == 0) {
    param_1 = puVar5[1];
  }
  uVar7 = FUN_10027c140(puVar5,param_1,param_3);
  uVar15 = (undefined4)((ulonglong)in_stack_ffffffffffffffb8 >> 0x20);
  if ((((uVar7 == 0) || (param_2 == uVar7)) ||
      (lVar4 = *(longlong *)(param_1 + 0x40), (int)param_2 < 1)) ||
     (uVar2 = *(uint *)(lVar4 + 0x30), uVar2 <= param_2)) {
code_r0x0001002836db:
    uVar12 = 0;
  }
  else {
    lVar9 = *(longlong *)(lVar4 + 0x28);
    if (lVar9 == 0) {
      if (uVar2 != 0) {
        uVar8 = uVar2 + 0x3f & 0xffffffc0;
        if (uVar8 < uVar2) {
          qfree(0);
          *(undefined8 *)(lVar4 + 0x28) = 0;
          goto code_r0x00010028365b;
        }
        lVar9 = qcalloc(uVar8,4);
        if (lVar9 == 0) {
          FUN_1000743d0(&UNK_1019b3968);
          pcVar6 = (code *)swi(3);
          uVar12 = (*pcVar6)();
          return uVar12;
        }
        *(longlong *)(lVar4 + 0x28) = lVar9;
        func_0x0001015f0dcc(lVar9,0xffffffff,(ulonglong)uVar2 << 2);
      }
      uVar15 = (undefined4)((ulonglong)in_stack_ffffffffffffffb8 >> 0x20);
      piVar11 = *(int **)(lVar4 + 0x20);
      uVar8 = 0;
      if (*(int *)(lVar4 + 0xc) != 0) {
        do {
          if (*piVar11 != 0x7ffffffe) {
            iVar14 = *(int *)(lVar4 + 0x20);
            lVar10 = func_0x0001015f0dd2(piVar11 + 1,0);
            uVar3 = *(uint *)(lVar10 + 1);
            if (uVar3 != 0) {
              if (uVar2 <= uVar3) {
                if (under_debugger == '\0') {
                  interr(0x62);
                  pcVar6 = (code *)swi(3);
                  uVar12 = (*pcVar6)();
                  return uVar12;
                }
                pcVar6 = (code *)swi(3);
                uVar12 = (*pcVar6)();
                return uVar12;
              }
              *(int *)(lVar9 + (ulonglong)uVar3 * 4) = (int)piVar11 - iVar14;
              piVar11 = (int *)FUN_10027f740(piVar11);
            }
          }
          uVar15 = (undefined4)((ulonglong)in_stack_ffffffffffffffb8 >> 0x20);
          uVar8 = uVar8 + 1;
        } while (uVar8 < *(uint *)(lVar4 + 0xc));
      }
    }
code_r0x00010028365b:
    iVar14 = *(int *)(lVar9 + uVar13 * 4);
    puVar1 = (uint *)(lVar9 + uVar13 * 4);
    if (iVar14 != -1) {
      if (iVar14 < 0) goto code_r0x0001002836db;
      FUN_100274ed0(puVar5,param_1,uVar13,param_2 >> 0x1f);
      if (*puVar1 != 0xffffffff) {
        if (under_debugger == '\0') {
          interr(0x8f);
          pcVar6 = (code *)swi(3);
          uVar12 = (*pcVar6)();
          return uVar12;
        }
        pcVar6 = (code *)swi(3);
        uVar12 = (*pcVar6)();
        return uVar12;
      }
      iVar14 = -1;
    }
    FUN_10027e8d0(*puVar5,lVar4,uVar13,iVar14,CONCAT44(uVar15,uVar7));
    *puVar1 = uVar7 | 0x80000000;
    *(uint *)(param_1 + 0x20) = *(uint *)(param_1 + 0x20) | 0x40;
    FUN_10027d730(*puVar5,4,2,uVar13,0);
    uVar12 = 1;
  }
  return uVar12;
}

