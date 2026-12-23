// requested: set_func_end
// resolved: set_func_end @ 1002243b0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void set_func_end(undefined8 *param_1,undefined8 *param_2)

{
  undefined8 uVar1;
  code *pcVar2;
  char cVar3;
  uint uVar4;
  undefined4 uVar5;
  int iVar6;
  undefined8 *puVar7;
  undefined8 *puVar8;
  ulonglong uVar9;
  longlong *plVar10;
  longlong *plVar11;
  undefined8 uVar12;
  longlong lVar13;
  undefined8 *puVar14;
  int iVar15;
  undefined8 *puVar16;
  longlong lVar17;
  longlong lVar18;
  undefined8 *puVar19;
  bool bVar20;
  undefined1 auStack_98 [32];
  undefined8 *puStack_78;
  undefined8 *puStack_70;
  longlong lStack_68;
  undefined8 *puStack_60;
  undefined8 *puStack_58;
  int iStack_50;
  char cStack_47;
  ulonglong uStack_40;
  
                    /* 0x2243b0  1633  set_func_end */
  lVar17 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  uStack_40 = _DAT_101fb7140 ^ (ulonglong)auStack_98;
  lVar18 = lVar17 + 0x588;
  puStack_78 = param_2;
  lStack_68 = lVar17;
  puVar7 = (undefined8 *)FUN_10013ab00(lVar18);
  if (puVar7 == (undefined8 *)0x0) goto code_r0x000100220a87;
  if ((*(uint *)(puVar7 + 2) >> 0xf & 1) == 0) {
    puVar8 = puVar7;
  }
  else {
    puVar8 = (undefined8 *)FUN_10013ab00(lVar18,puVar7[3]);
    if ((puVar8 != (undefined8 *)0x0) && ((*(uint *)(puVar8 + 2) >> 0xf & 1) != 0)) {
      puVar8 = (undefined8 *)FUN_10013ab00(lVar18,puVar8[3]);
    }
  }
  uVar4 = FUN_10006d8f0(lVar17,param_2,4);
  if ((uVar4 & 0x600) == 0x200) {
    param_2 = (undefined8 *)FUN_10006dd90(lVar17,param_2);
    puStack_78 = param_2;
  }
  puStack_60 = param_2;
  if (param_2 == (undefined8 *)puVar7[1]) goto code_r0x000100220a87;
  uVar9 = func_0x000100131b40();
  puVar19 = param_2;
  if ((uVar9 & 2) == 0) {
    puStack_70 = puVar8;
    FUN_10013af10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588,puVar8);
    uVar1 = *puVar7;
    plVar10 = (longlong *)FUN_10021a110(lVar17,puVar8,param_2);
    if (plVar10 == (longlong *)0x0) {
code_r0x000100220878:
      puVar19 = puStack_78;
    }
    else {
      if (((undefined8 *)*plVar10 == puStack_78) &&
         ((undefined8 *)*plVar10 != (undefined8 *)*puVar8)) {
        cVar3 = FUN_100216aa0(puStack_78,puVar8);
        if ((cVar3 != '\0') &&
           (cVar3 = FUN_100216b80(lVar17,*plVar10,(longlong)puStack_78 + -1), cVar3 != '\0')) {
          uVar5 = FUN_10013a9d0(lVar18,uVar1);
          plVar11 = (longlong *)FUN_10013aea0(lVar18,uVar5);
          if ((plVar11 != (longlong *)0x0) && (*plVar11 == *plVar10)) {
            puVar16 = (undefined8 *)plVar10[1];
            cVar3 = FUN_100214de0(lVar17,puVar8,plVar10,0);
            puVar19 = puStack_78;
            if (cVar3 != '\0') {
              puVar19 = puVar16;
            }
            goto code_r0x00010022087d;
          }
        }
        goto code_r0x000100220878;
      }
      puVar19 = puStack_78;
    }
code_r0x00010022087d:
    puStack_78 = puVar19;
    FUN_10013bc10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588,puVar8);
  }
  plVar10 = (longlong *)FUN_10013ab00(lVar17 + 0x538,param_1);
  plVar11 = (longlong *)FUN_10013ab00(lVar17 + 0x538,(longlong)puVar19 + -1);
  if ((plVar10 == (longlong *)0x0) || (plVar11 == (longlong *)0x0)) goto code_r0x000100220a87;
  if (*plVar10 != *plVar11) {
    if (param_2 != puVar19) {
      if (under_debugger == '\0') {
        interr(0x608);
        pcVar2 = (code *)swi(3);
        (*pcVar2)();
        return;
      }
      pcVar2 = (code *)swi(3);
      (*pcVar2)();
      return;
    }
    goto code_r0x000100220a87;
  }
  uVar5 = FUN_10013ae20(lVar18,param_1);
  cVar3 = func_0x00010013b110(lVar18,uVar5,puVar19);
  if (cVar3 == '\0') {
    if (param_2 != puVar19) {
      if (under_debugger == '\0') {
        interr(0x609);
        pcVar2 = (code *)swi(3);
        (*pcVar2)();
        return;
      }
      pcVar2 = (code *)swi(3);
      (*pcVar2)();
      return;
    }
    goto code_r0x000100220a87;
  }
  puStack_70 = puVar7;
  FUN_10013af10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588,puVar7);
  FUN_10006c370(0x23,puVar7,puVar19);
  FUN_10013bc10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588,puVar7);
  puVar8 = (undefined8 *)puVar7[1];
  puVar16 = puVar19;
  puStack_70 = puVar8;
  cVar3 = FUN_10013b600(lVar18,uVar5,puVar19);
  if (cVar3 == '\0') {
    if (under_debugger == '\0') {
      interr(0x60a);
      pcVar2 = (code *)swi(3);
      (*pcVar2)();
      return;
    }
    pcVar2 = (code *)swi(3);
    (*pcVar2)();
    return;
  }
  if ((*(uint *)(puVar7 + 2) >> 0xf & 1) != 0) {
    lVar17 = *(longlong *)(lRam0000000101fddb40 + 0x668);
    FUN_10013af10(lVar17 + 0x588,puVar7);
    puStack_58 = puVar7;
    FUN_10021f490(lVar17,puVar7);
    lVar17 = lStack_68;
    puVar19 = puStack_78;
    uVar1 = puVar7[3];
    iStack_50 = 0;
    puVar14 = puVar7;
    if (((*(uint *)(puVar7 + 2) >> 0xf & 1) != 0) && (0 < *(int *)(puVar7 + 4))) {
      while( true ) {
        iVar6 = iStack_50;
        uVar12 = FUN_10013ab00(lVar18,*(undefined8 *)(puVar7[5] + (longlong)iStack_50 * 8));
        puVar16 = param_1;
        lVar13 = FUN_10021a110(lVar17,uVar12,param_1);
        if (lVar13 != 0) {
          *(undefined8 **)(lVar13 + 8) = puVar19;
          puVar16 = (undefined8 *)CONCAT71((int7)((ulonglong)puVar16 >> 8),1);
          FUN_100222ef0(lVar17,uVar12,puVar16);
        }
        if (*(int *)(puVar7 + 4) <= iVar6 + 1) break;
        iStack_50 = iVar6 + 1;
      }
      puVar8 = puStack_70;
      param_2 = puStack_60;
      puVar14 = puStack_58;
    }
    lVar17 = lStack_68;
    puVar7 = (undefined8 *)FUN_10021b5c0(lStack_68,uVar1);
    if (puVar7 == (undefined8 *)0x0) {
      if (puVar14 != (undefined8 *)0x0) {
        FUN_10013bc10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588,puVar14);
      }
      goto code_r0x000100220a87;
    }
    if (puVar14 != (undefined8 *)0x0) {
      FUN_10013bc10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588,puVar14);
    }
    puVar19 = puStack_78;
  }
  if (puVar8 < puVar19) {
    if (param_2 < puVar19) {
      bVar20 = param_2 == puVar8;
code_r0x000100220b0f:
      if (!bVar20) {
        FUN_100254ba0(lVar17,puVar7,param_2,puVar8);
        puVar16 = param_2;
      }
    }
    else if (param_2 != (undefined8 *)*puVar7) {
      puVar16 = param_2;
      cVar3 = FUN_10008d6c0(lVar17,puVar7,param_2);
      if (cVar3 == '\0') {
        puVar16 = param_2;
        param_2 = (undefined8 *)FUN_10021b810(lVar17,puVar7,param_2);
      }
      bVar20 = param_2 == (undefined8 *)0xffffffffffffffff;
      goto code_r0x000100220b0f;
    }
    puVar14 = (undefined8 *)FUN_100075170(lVar17,puVar8);
    if (puVar14 == (undefined8 *)0xffffffffffffffff) {
      puVar14 = puVar8;
    }
    FUN_10021e1d0(puVar14,puVar19);
  }
  else {
    FUN_100218050(lVar17,puVar7);
    uVar9 = func_0x000100131b40();
    if ((uVar9 & 2) == 0) {
      FUN_100251650(puVar19,puVar8);
    }
    puVar16 = puVar19;
    FUN_1002514d0(lVar17,puVar7,puVar19,puVar8);
    puVar16 = (undefined8 *)CONCAT71((int7)((ulonglong)puVar16 >> 8),1);
    cVar3 = FUN_10021f660(lVar17,puVar7,puVar16);
    if ((cVar3 != '\0') && (iVar6 = *(int *)(puVar7 + 0x10), iVar6 != 0)) {
      do {
        bVar20 = true;
        iVar15 = 0;
        if (0 < iVar6) {
          lVar18 = 0;
          do {
            puVar8 = (undefined8 *)(puVar7[0x11] + lVar18);
            cVar3 = xrefblk_t_first_to(&puStack_58,*puVar8,5);
            puVar16 = puStack_58;
            while (puStack_58 = puVar16, cVar3 != '\0') {
              if ((1 < (byte)(cStack_47 - 0x10U)) &&
                 ((puVar16 < (undefined8 *)*puVar8 || ((undefined8 *)puVar8[1] <= puVar16)))) {
                if (puVar16 == (undefined8 *)0xffffffffffffffff) {
code_r0x000100220c20:
                  iVar6 = -1;
                }
                else if ((puVar16 < (undefined8 *)*puVar7) || ((undefined8 *)puVar7[1] <= puVar16))
                {
                  lVar13 = FUN_10021a110(lVar17,puVar7);
                  if (lVar13 == 0) goto code_r0x000100220c20;
                  iVar6 = (int)(lVar13 - puVar7[0x11] >> 4) + 1;
                }
                else {
                  iVar6 = 0;
                }
                if (-1 < iVar6) goto code_r0x000100220c54;
              }
              cVar3 = func_0x0001000b56b0(&puStack_58);
              puVar16 = puStack_58;
            }
            cVar3 = FUN_100214de0(lVar17,puVar7,puVar8,1);
            puVar16 = puVar8;
            if (cVar3 == '\0') {
code_r0x000100220c54:
              iVar15 = iVar15 + 1;
              lVar18 = lVar18 + 0x10;
            }
            else {
              bVar20 = false;
            }
            iVar6 = *(int *)(puVar7 + 0x10);
          } while (iVar15 < iVar6);
        }
      } while (!bVar20);
      puVar8 = puStack_70;
    }
    FUN_10021f970(lVar17,puVar7);
  }
  if ((puVar19 < puVar8) && (uVar9 = func_0x000100131b40(), (uVar9 & 2) == 0)) {
    FUN_100222130(lVar17,puVar7,1);
  }
  else {
    FUN_100222130(lVar17,puVar7,(ulonglong)puVar16 & 0xffffffffffffff00);
  }
code_r0x000100220a87:
  FUN_1015efaf0(uStack_40 ^ (ulonglong)auStack_98);
  return;
}

