// FUN_13000fcd0 @ 13000fcd0


undefined8 FUN_13000fcd0(longlong param_1,int *param_2,undefined8 *param_3)

{
  int *piVar1;
  code *pcVar2;
  char cVar3;
  byte bVar4;
  uint uVar5;
  int iVar6;
  ulonglong uVar7;
  ulonglong uVar8;
  ulonglong uVar9;
  undefined4 extraout_var;
  longlong *plVar10;
  undefined4 *puVar11;
  undefined8 uVar12;
  short sVar13;
  
  uVar7 = get_tinfo_property(*param_3,2);
  uVar7 = uVar7 & 0xffffffffffffff3f;
  if ((char)uVar7 == '\x01') goto LAB_130010042;
  uVar8 = get_tinfo_size(0,*param_3,0);
  piVar1 = (int *)(param_1 + 0x78);
  uVar9 = FUN_130009220(piVar1);
  uVar7 = get_tinfo_property(*param_3,2);
  if ((10 < ((byte)uVar7 & 0xf)) && (uVar7 = uVar7 & 0xffffffffffffff3f, (char)uVar7 != '-')) {
    iVar6 = *piVar1;
    if (iVar6 == 5) {
      uVar7 = uVar9 * 2;
      if (uVar8 <= uVar7) {
        uVar5 = get_tinfo_property(*param_3,2);
        uVar7 = 0;
        if (((uVar5 & 0x3f) == 0xd) || ((uVar5 & 0x3f) == 0x1d)) {
          iVar6 = 1;
          if (uVar9 < uVar8) {
            *param_2 = 4;
            param_2[2] = 0x50004;
          }
          else {
            *param_2 = 3;
            param_2[2] = 4;
          }
          goto LAB_13000ff69;
        }
      }
    }
    else {
      uVar7 = (ulonglong)(iVar6 - 1U);
      if (iVar6 - 1U < 2) {
        iVar6 = FUN_13000ea90(param_2,param_3,uVar8,uVar9);
        uVar7 = CONCAT44(extraout_var,iVar6);
        goto LAB_13000ff69;
      }
      if (iVar6 != 3) goto LAB_13000ff91;
      uVar7 = uVar9 * 2;
      if (uVar8 <= uVar7) {
        uVar5 = get_tinfo_property(*param_3,2);
        uVar7 = 0;
        if (((uVar5 & 0x3f) == 0xd) || ((uVar5 & 0x3f) == 0x1d)) {
          if (uVar8 <= uVar9) {
            *param_2 = 3;
            param_2[2] = 2;
            goto LAB_13000ff64;
          }
          iVar6 = 3;
          goto LAB_13000ff69;
        }
      }
    }
    iVar6 = 4;
    goto LAB_13000ff69;
  }
  if (*piVar1 == 5) {
    if (uVar9 < uVar8) {
      if (param_2 != (int *)0x0) {
        cVar3 = getinf_flag(3,0x20);
        if (cVar3 == '\0') {
          uVar7 = cleanup_argloc(param_2);
          param_2[2] = 0x50004;
        }
        else {
          uVar7 = cleanup_argloc(param_2);
          param_2[2] = 0x40005;
        }
LAB_13000ff5e:
        *param_2 = 4;
      }
    }
    else {
      *param_2 = 3;
      param_2[2] = 4;
    }
LAB_13000ff64:
    iVar6 = 1;
  }
  else {
    bVar4 = get_tinfo_property(*param_3,2);
    uVar7 = 0;
    if ((bVar4 & 0xf) != 9) {
      if (uVar9 < uVar8) {
        if (param_2 != (int *)0x0) {
          cVar3 = getinf_flag(3,0x20);
          if (cVar3 == '\0') {
            uVar7 = cleanup_argloc(param_2);
            param_2[2] = 0x30002;
          }
          else {
            uVar7 = cleanup_argloc(param_2);
            param_2[2] = 0x20003;
          }
          goto LAB_13000ff5e;
        }
      }
      else {
        *param_2 = 3;
        param_2[2] = 2;
      }
      goto LAB_13000ff64;
    }
    if (uVar9 < uVar8) {
      if (uVar9 == 4) {
        param_2[2] = 0x210020;
        *param_2 = 4;
        iVar6 = 2;
      }
      else {
        if (param_2 != (int *)0x0) {
          cVar3 = getinf_flag(3,0x20);
          if (cVar3 != '\0') {
            uVar7 = cleanup_argloc(param_2);
            param_2[2] = 0x200022;
            *param_2 = 4;
            iVar6 = 2;
            goto LAB_13000ff69;
          }
          uVar7 = cleanup_argloc(param_2);
          param_2[2] = 0x220020;
          *param_2 = 4;
        }
        iVar6 = 2;
      }
    }
    else {
      *param_2 = 3;
      param_2[2] = 0x20;
      iVar6 = 2;
    }
  }
LAB_13000ff69:
  if (iVar6 == 0) {
    return uVar7 & 0xffffffffffffff00;
  }
  if (iVar6 != 1) {
    if (iVar6 == 2) goto LAB_130010042;
    if (iVar6 != 3) {
      if (iVar6 != 4) {
        if (*under_debugger_exref == (code)0x0) {
                    /* WARNING: Subroutine does not return */
          interr(0x288f);
        }
        pcVar2 = (code *)swi(3);
        uVar12 = (*pcVar2)();
        return uVar12;
      }
LAB_13000ff91:
      *param_2 = 3;
      param_2[2] = 2;
      return CONCAT71((int7)(uVar7 >> 8),1);
    }
    plVar10 = (longlong *)qalloc_or_throw(0x18);
    if (plVar10 == (longlong *)0x0) {
      plVar10 = (longlong *)0x0;
    }
    else {
      *plVar10 = 0;
      plVar10[1] = 0;
      plVar10[2] = 0;
    }
    puVar11 = (undefined4 *)FUN_130019670(plVar10);
    *puVar11 = 3;
    puVar11[2] = 2;
    *(undefined2 *)(puVar11 + 4) = 0;
    sVar13 = (short)uVar9;
    *(short *)((longlong)puVar11 + 0x12) = sVar13;
    puVar11 = (undefined4 *)FUN_130019670(plVar10);
    *puVar11 = 3;
    puVar11[2] = 3;
    *(short *)(puVar11 + 4) = sVar13;
    *(short *)((longlong)puVar11 + 0x12) = (short)uVar8 - sVar13;
    cleanup_argloc(param_2);
    if (plVar10 != (longlong *)0x0) {
      *param_2 = 2;
      *(longlong **)(param_2 + 2) = plVar10;
    }
  }
  uVar7 = FUN_130017bd0(piVar1,param_2,param_3,0xffffffff);
LAB_130010042:
  return CONCAT71((int7)(uVar7 >> 8),1);
}

