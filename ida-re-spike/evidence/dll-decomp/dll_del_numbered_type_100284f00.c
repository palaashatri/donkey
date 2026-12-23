// requested: del_numbered_type
// resolved: del_numbered_type @ 100284f00


undefined8 del_numbered_type(longlong param_1,uint param_2)

{
  ulonglong uVar1;
  uint uVar2;
  int iVar3;
  undefined8 *puVar4;
  code *pcVar5;
  longlong lVar6;
  longlong lVar7;
  int *piVar8;
  longlong lVar9;
  undefined8 uVar10;
  uint uVar11;
  ulonglong uVar12;
  byte bVar13;
  uint uVar14;
  undefined4 uVar15;
  undefined8 in_stack_ffffffffffffff98;
  longlong lStack_58;
  ulonglong uStack_50;
  undefined8 uStack_48;
  
                    /* 0x284f00  295  del_numbered_type */
  uVar15 = (undefined4)((ulonglong)in_stack_ffffffffffffff98 >> 0x20);
  uVar14 = param_2 >> 0x1f;
  puVar4 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  uVar11 = param_2 & 0x7fffffff;
  if (-1 < (int)param_2) {
    uVar11 = param_2;
  }
  uVar12 = (ulonglong)uVar11;
  if (param_1 == 0) {
    param_1 = puVar4[1];
  }
  bVar13 = (byte)(param_2 >> 0x1f);
  if (param_1 == 0) {
    return 0;
  }
  lVar9 = *(longlong *)(param_1 + 0x40);
  if (lVar9 == 0) {
    return 0;
  }
  if ((*(byte *)(lVar9 + 8) & 2) == 0) {
    return 0;
  }
  uVar2 = *(uint *)(lVar9 + 0x30);
  if (uVar2 <= uVar11) {
    return 0;
  }
  lVar6 = *(longlong *)(lVar9 + 0x28);
  uVar11 = 0;
  if (lVar6 != 0) goto code_r0x000100274fd9;
  lVar6 = 0;
  if (uVar2 == 0) {
code_r0x000100274f7e:
    uVar15 = (undefined4)((ulonglong)in_stack_ffffffffffffff98 >> 0x20);
    piVar8 = *(int **)(lVar9 + 0x20);
    if (*(int *)(lVar9 + 0xc) != 0) {
      do {
        if (*piVar8 != 0x7ffffffe) {
          iVar3 = *(int *)(lVar9 + 0x20);
          lVar7 = func_0x0001015f0dd2(piVar8 + 1,0);
          uVar14 = *(uint *)(lVar7 + 1);
          if (uVar14 != 0) {
            if (uVar2 <= uVar14) {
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
            *(int *)(lVar6 + (ulonglong)uVar14 * 4) = (int)piVar8 - iVar3;
            piVar8 = (int *)FUN_10027f740(piVar8);
          }
        }
        uVar15 = (undefined4)((ulonglong)in_stack_ffffffffffffff98 >> 0x20);
        uVar11 = uVar11 + 1;
      } while (uVar11 < *(uint *)(lVar9 + 0xc));
    }
  }
  else {
    uVar14 = uVar2 + 0x3f & 0xffffffc0;
    if (uVar2 <= uVar14) {
      lVar6 = qcalloc(uVar14,4);
      if (lVar6 == 0) {
        FUN_1000743d0(&UNK_1019b3968);
        pcVar5 = (code *)swi(3);
        uVar10 = (*pcVar5)();
        return uVar10;
      }
      *(longlong *)(lVar9 + 0x28) = lVar6;
      func_0x0001015f0dcc(lVar6,0xffffffff,(ulonglong)uVar2 << 2);
      goto code_r0x000100274f7e;
    }
    func_0x0001003afc60(0);
    *(undefined8 *)(lVar9 + 0x28) = 0;
  }
  uVar14 = (uint)bVar13;
code_r0x000100274fd9:
  if (*(int *)(lVar6 + uVar12 * 4) == -1) {
    return 0;
  }
  lStack_58 = 0;
  uStack_50 = 0;
  uStack_48 = 0;
  uVar11 = *(uint *)(lVar6 + uVar12 * 4);
  if ((char)uVar14 == '\0') {
    if (-1 < (int)uVar11) {
      lVar6 = (ulonglong)uVar11 + *(longlong *)(lVar9 + 0x20) + 4;
      if ((lVar6 == 0) || (lVar7 = func_0x0001015f0e20(lVar6), lVar7 == 0)) {
        uStack_50 = 0;
      }
      else {
        uVar1 = lVar7 + 1;
        if (uVar1 != 0) {
          lStack_58 = qvector_reserve(&lStack_58,0,uVar1,1);
        }
        uStack_50 = uVar1;
        func_0x0001015f0dc6(lStack_58,lVar6,lVar7);
        *(undefined1 *)(lStack_58 + lVar7) = 0;
      }
    }
    lVar6 = *(longlong *)(lVar9 + 0x28);
    uVar14 = (uint)bVar13;
  }
  uVar2 = *(uint *)(lVar6 + uVar12 * 4);
  if ((int)uVar11 < 0) {
    FUN_10027e8d0(*puVar4,lVar9,uVar12,uVar2,CONCAT44(uVar15,0xffffffff));
    *(undefined4 *)(lVar6 + uVar12 * 4) = 0xffffffff;
  }
  else if (uVar2 != 0xffffffff) {
    FUN_10027a8f0(puVar4,lVar9,(ulonglong)uVar2 + *(longlong *)(lVar9 + 0x20),uVar14);
    *(undefined4 *)(*(longlong *)(lVar9 + 0x28) + uVar12 * 4) = 0xffffffff;
  }
  *(uint *)(param_1 + 0x20) = *(uint *)(param_1 + 0x20) | 0x40;
  lVar9 = lStack_58;
  if (uStack_50 < 2) {
    lVar9 = 0;
  }
  FUN_10027d730(*puVar4,2,bVar13,uVar12,lVar9);
  if (lStack_58 != 0) {
    uStack_50 = 0;
    func_0x0001003afc60();
  }
  return 1;
}

