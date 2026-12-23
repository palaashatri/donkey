// requested: append_func_tail
// resolved: append_func_tail @ 100223200


bool append_func_tail(ulonglong *param_1,ulonglong *param_2,ulonglong param_3)

{
  ulonglong *puVar1;
  longlong lVar2;
  code *pcVar3;
  undefined4 uVar4;
  undefined4 uVar5;
  char cVar6;
  undefined1 uVar7;
  uint uVar8;
  int iVar9;
  ulonglong *puVar10;
  longlong lVar11;
  longlong lVar12;
  ulonglong uVar13;
  ulonglong uVar14;
  ulonglong uVar15;
  ulonglong *puVar16;
  ulonglong *puVar17;
  ulonglong *puStack_b8;
  ulonglong uStack_b0;
  ulonglong uStack_a8;
  ulonglong uStack_a0;
  undefined8 uStack_98;
  undefined8 uStack_90;
  undefined8 uStack_88;
  undefined8 uStack_80;
  undefined4 uStack_78;
  undefined4 uStack_74;
  undefined8 uStack_70;
  undefined4 uStack_68;
  undefined8 uStack_60;
  undefined4 uStack_58;
  undefined8 uStack_50;
  undefined4 uStack_48;
  undefined8 uStack_40;
  undefined4 uStack_38;
  undefined8 uStack_30;
  
                    /* 0x223200  47  append_func_tail */
  lVar2 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  FUN_10013af10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588);
  if ((param_1 == (ulonglong *)0x0) || (((uint)param_1[2] >> 0xf & 1) != 0)) {
    FUN_10013bc10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588,param_1);
    return false;
  }
  puVar10 = (ulonglong *)FUN_10013ab00(lVar2 + 0x588,param_2);
  uVar13 = param_3;
  if (puVar10 == (ulonglong *)0x0) {
code_r0x00010021610b:
    param_3 = uVar13;
    if ((uVar13 == 0xffffffffffffffff) &&
       (param_3 = FUN_1002190e0(lVar2,param_2,param_1,0), param_3 == 0xffffffffffffffff)) {
      FUN_10013bc10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588,param_1);
      return false;
    }
  }
  else {
    if ((ulonglong *)*puVar10 != param_2) {
      FUN_10013bc10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588,param_1);
      return false;
    }
    if (((uint)puVar10[2] >> 0xf & 1) == 0) {
      FUN_10013bc10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588,param_1);
      return false;
    }
    uVar13 = puVar10[1];
    if (param_3 == 0xffffffffffffffff) goto code_r0x00010021610b;
    if (uVar13 != param_3) {
      FUN_10013bc10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588,param_1);
      return false;
    }
  }
  if (puVar10 == (ulonglong *)0x0) {
    lVar11 = FUN_10013ab00(lVar2 + 0x538,param_2);
    lVar12 = FUN_10013ab00(lVar2 + 0x538,param_3 - 1);
    if ((lVar11 == 0) || (lVar11 != lVar12)) {
      FUN_10013bc10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588,param_1);
      return false;
    }
    cVar6 = is_spec_ea(param_2);
    if (cVar6 != '\0') {
      FUN_10013bc10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588,param_1);
      return false;
    }
    uVar8 = FUN_10006d8f0(lVar2,param_2,4);
    if (((uVar8 & 0x600) == 0x200) ||
       (uVar8 = FUN_10006d8f0(lVar2,param_3,4), (uVar8 & 0x600) == 0x200)) {
      FUN_10013bc10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588,param_1);
      return false;
    }
    uVar13 = func_0x000100131b40();
    if ((uVar13 & 2) == 0) {
      cVar6 = FUN_1002170d0(lVar2,param_1,param_2);
      if (cVar6 != '\0') {
        uVar7 = FUN_1002206e0(lVar2,(longlong)param_2 - 1);
        FUN_10013bc10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588,param_1);
        return (bool)uVar7;
      }
      lVar11 = FUN_10021a110(lVar2,param_1,param_3);
      if (((lVar11 != 0) && (cVar6 = FUN_100216aa0(param_3,param_1), cVar6 != '\0')) &&
         (cVar6 = FUN_100216b80(lVar2,param_2,param_3), cVar6 != '\0')) {
        iVar9 = FUN_1002212c0(lVar2,param_3,param_2);
        FUN_10013bc10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588,param_1);
        return iVar9 == 0;
      }
    }
    uStack_98 = 0;
    uStack_88 = 0;
    uStack_80 = 0;
    uStack_78 = 0xffffffff;
    uStack_74 = 0;
    uStack_70 = 0;
    uStack_68 = 0;
    uStack_60 = 0;
    uStack_58 = 0;
    uStack_50 = 0;
    uStack_48 = 0;
    uStack_40 = 0;
    uStack_38 = 0;
    uStack_30 = 0;
    uStack_a8 = (ulonglong)((uint)param_1[2] & 0x40) | 0x8000;
    uStack_a0 = *param_1;
    uStack_90 = 0;
    puStack_b8 = param_2;
    uStack_b0 = param_3;
    cVar6 = FUN_10013a660(lVar2 + 0x588,&puStack_b8);
    if (cVar6 == '\0') {
      FUN_10013bc10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588,param_1);
      return false;
    }
    puVar10 = (ulonglong *)FUN_10013ab00(lVar2 + 0x588,param_2);
  }
  lVar11 = 0;
  if (((int)param_1[0x10] == 0) || (cVar6 = FUN_10021f660(lVar2,param_1,1), cVar6 == '\0')) {
code_r0x00010021651d:
    puVar17 = param_1 + 0x10;
    uVar13 = (ulonglong)((int)*puVar17 + 1);
    if (uVar13 << 4 < uVar13) {
      param_1[0x11] = 0;
code_r0x00010021678f:
      FUN_1000743d0(&UNK_1019ad8c8);
      pcVar3 = (code *)swi(3);
      uVar7 = (*pcVar3)();
      return (bool)uVar7;
    }
    uVar13 = qrealloc(param_1[0x11]);
    param_1[0x11] = uVar13;
    if (uVar13 == 0) goto code_r0x00010021678f;
    puVar16 = (ulonglong *)(uVar13 + lVar11 * 0x10);
    func_0x0001015f0dc6(puVar16 + 2,puVar16,
                        ((longlong)(int)*puVar17 * 0x10 - (longlong)puVar16) + uVar13 &
                        0xfffffffffffffff0);
    uVar4 = *(undefined4 *)((longlong)puVar10 + 4);
    uVar13 = puVar10[1];
    uVar5 = *(undefined4 *)((longlong)puVar10 + 0xc);
    *(int *)puVar16 = (int)*puVar10;
    *(undefined4 *)((longlong)puVar16 + 4) = uVar4;
    *(int *)(puVar16 + 1) = (int)uVar13;
    *(undefined4 *)((longlong)puVar16 + 0xc) = uVar5;
    *(int *)puVar17 = (int)*puVar17 + 1;
    FUN_100222ef0(lVar2,param_1,1);
  }
  else {
    puVar17 = (ulonglong *)param_1[0x11];
    uVar13 = (ulonglong)(int)param_1[0x10];
    puVar16 = puVar17;
    if (0 < (longlong)uVar13) {
      uVar15 = uVar13;
      do {
        uVar14 = uVar15 >> 1;
        if (*puVar10 < puVar16[uVar14 * 2]) {
          iVar9 = 1;
        }
        else if (puVar16[uVar14 * 2] < *puVar10) {
          iVar9 = -1;
        }
        else if (puVar10[1] < puVar16[uVar14 * 2 + 1]) {
          iVar9 = 1;
        }
        else {
          iVar9 = -(uint)(puVar16[uVar14 * 2 + 1] < puVar10[1]);
        }
        if (iVar9 < 0) {
          puVar16 = puVar16 + uVar14 * 2 + 2;
          uVar14 = uVar15 + (-1 - uVar14);
        }
        uVar15 = uVar14;
      } while (0 < (longlong)uVar14);
    }
    lVar11 = (longlong)puVar16 - (longlong)puVar17 >> 4;
    if ((((puVar16 == puVar17 + uVar13 * 2) || (*puVar10 < *puVar16)) ||
        ((*puVar16 < *puVar10 || ((puVar10[1] < puVar16[1] || (puVar16[1] < puVar10[1])))))) &&
       (lVar11 != -1)) goto code_r0x00010021651d;
  }
  uVar13 = *param_1;
  lVar11 = 0;
  if ((int)puVar10[4] != 0) {
    FUN_10021f490(lVar2,puVar10);
    puVar1 = (ulonglong *)puVar10[5];
    puVar17 = puVar1;
    uVar15 = (longlong)(int)puVar10[4];
    while (uVar14 = uVar15, 0 < (longlong)uVar14) {
      uVar15 = uVar14 >> 1;
      if (puVar17[uVar15] < uVar13) {
        puVar17 = puVar17 + uVar15 + 1;
        uVar15 = uVar14 + (-1 - uVar15);
      }
    }
    lVar11 = (longlong)puVar17 - (longlong)puVar1 >> 3;
    if (((puVar17 != puVar1 + (int)puVar10[4]) && (*puVar17 == uVar13)) || (lVar11 == -1))
    goto code_r0x000100216694;
  }
  uVar15 = (ulonglong)((int)puVar10[4] + 1);
  if (uVar15 * 8 < uVar15) {
    puVar10[5] = 0;
  }
  else {
    uVar15 = qrealloc(puVar10[5]);
    puVar10[5] = uVar15;
    if (uVar15 != 0) {
      puVar17 = (ulonglong *)(uVar15 + lVar11 * 8);
      func_0x0001015f0dc6(puVar17 + 1,puVar17,
                          ((longlong)(int)puVar10[4] * 8 - (longlong)puVar17) + uVar15 &
                          0xfffffffffffffff8);
      *puVar17 = uVar13;
      iVar9 = (int)puVar10[4] + 1;
      *(int *)(puVar10 + 4) = iVar9;
      if (*(ulonglong *)(lVar2 + 0x188) <= (ulonglong)(longlong)iVar9) {
        puVar10[2] = puVar10[2] | 0x40;
        FUN_1002220a0(lVar2,puVar10,0);
      }
      FUN_100222df0(lVar2,puVar10,1);
code_r0x000100216694:
      uVar13 = func_0x000100131b40();
      if (((uVar13 & 2) == 0) &&
         (puVar16 + 2 < (ulonglong *)((longlong)(int)param_1[0x10] * 0x10 + param_1[0x11]))) {
        uVar13 = puVar16[2];
        uVar15 = *param_1;
        if ((*puVar16 < uVar15) && (uVar15 < uVar13)) {
          uVar13 = uVar15;
        }
        FUN_100254ba0(lVar2,param_1,uVar13);
      }
      FUN_10021e1d0(*puVar10,puVar10[1]);
      if (pcRam0000000101fddab8 != (code *)0x0) {
        (*pcRam0000000101fddab8)(*puVar10,puVar10[1] - *puVar10);
      }
      FUN_10006c370(0x27,param_1,puVar10);
      param_1[2] = param_1[2] & 0xffffffffffffff7f;
      FUN_100222130(lVar2,param_1,0);
      FUN_10013bc10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588,param_1);
      return true;
    }
  }
  FUN_1000743d0(&UNK_1019ad8e0);
  pcVar3 = (code *)swi(3);
  uVar7 = (*pcVar3)();
  return (bool)uVar7;
}

