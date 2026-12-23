// requested: 0x130004c90
// resolved: FUN_130004c90 @ 130004c90


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_130004c90(longlong param_1,longlong *param_2)

{
  ushort uVar1;
  undefined2 uVar2;
  undefined4 uVar3;
  undefined4 uVar4;
  undefined4 uVar5;
  undefined4 uVar6;
  longlong lVar7;
  longlong lVar8;
  longlong lVar9;
  longlong lVar10;
  longlong *plVar11;
  longlong *plVar12;
  undefined1 uVar13;
  undefined1 uVar14;
  undefined1 uVar15;
  char cVar16;
  int iVar17;
  ulonglong uVar18;
  longlong *plVar19;
  longlong *plVar20;
  longlong lVar21;
  ulonglong uVar22;
  longlong lVar23;
  undefined8 uVar24;
  uint uVar25;
  ulonglong uVar26;
  undefined1 auStack_1f8 [32];
  ulonglong uStack_1d8;
  undefined8 uStack_1d0;
  ulonglong auStack_1c8 [2];
  longlong alStack_1b8 [2];
  undefined8 uStack_1a8;
  short sStack_1a0;
  char cStack_18f;
  ulonglong uStack_188;
  longlong lStack_180;
  char cStack_167;
  short sStack_162;
  ulonglong uStack_48;
  
  uStack_48 = _DAT_130011c40 ^ (ulonglong)auStack_1f8;
  lVar23 = *(longlong *)(param_1 + 0x10);
  uVar1 = *(ushort *)(param_2 + 3);
  if (((int)(uint)uVar1 < *(int *)(lVar23 + 0x68)) || (*(int *)(lVar23 + 0x6c) <= (int)(uint)uVar1))
  {
    uVar25 = 0;
  }
  else {
    uVar25 = *(uint *)(*(longlong *)(lVar23 + 0x70) + 8 +
                      (longlong)(int)((uint)uVar1 - *(int *)(lVar23 + 0x68)) * 0x10);
  }
  uVar13 = func_0x00013000a51a(param_2[2],0);
  uVar14 = func_0x00013000a51a(param_2[2],1);
  lVar23 = 2;
  uVar15 = func_0x00013000a51a(param_2[2],2);
  *(uint *)(param_1 + 0xc60) = ~uVar25 & 1;
  func_0x00013000a4c0(*(undefined8 *)(param_1 + 0xf8),param_2[2],0x143);
  if ((uVar25 >> 8 & 1) != 0) {
    uStack_1d8 = CONCAT44(uStack_1d8._4_4_,1);
    FUN_130003ac0(param_1,param_2,param_2 + 5,uVar13);
  }
  if ((uVar25 >> 9 & 1) != 0) {
    uStack_1d8 = CONCAT44(uStack_1d8._4_4_,1);
    FUN_130003ac0(param_1,param_2,param_2 + 10,uVar14);
  }
  if ((uVar25 >> 10 & 1) != 0) {
    uStack_1d8 = CONCAT44(uStack_1d8._4_4_,1);
    FUN_130003ac0(param_1,param_2,param_2 + 0xf,uVar15);
  }
  if ((uVar25 & 4) != 0) {
    uStack_1d8 = uStack_1d8 & 0xffffffff00000000;
    FUN_130003ac0(param_1,param_2,param_2 + 5,uVar13);
  }
  if ((uVar25 & 8) != 0) {
    uStack_1d8 = uStack_1d8 & 0xffffffff00000000;
    FUN_130003ac0(param_1,param_2,param_2 + 10,uVar14);
  }
  if ((uVar25 & 0x10) != 0) {
    uStack_1d8 = uStack_1d8 & 0xffffffff00000000;
    FUN_130003ac0(param_1,param_2,param_2 + 0xf,uVar15);
  }
  cVar16 = func_0x00013000a4d8(param_2[2]);
  if (cVar16 == '\x01') {
    *(undefined4 *)(param_1 + 0xc60) = 0;
  }
  if (*(int *)(param_1 + 0xc60) != 0) {
    lVar21 = 2;
    plVar11 = param_2;
    plVar12 = alStack_1b8;
    do {
      plVar20 = plVar12;
      plVar19 = plVar11;
      lVar9 = plVar19[1];
      lVar10 = plVar19[2];
      lVar7 = plVar19[3];
      *plVar20 = *plVar19;
      plVar20[1] = lVar9;
      lVar9 = plVar19[4];
      lVar8 = plVar19[5];
      plVar20[2] = lVar10;
      plVar20[3] = lVar7;
      lVar10 = plVar19[6];
      lVar7 = plVar19[7];
      plVar20[4] = lVar9;
      plVar20[5] = lVar8;
      lVar9 = plVar19[8];
      lVar8 = plVar19[9];
      plVar20[6] = lVar10;
      plVar20[7] = lVar7;
      lVar10 = plVar19[10];
      lVar7 = plVar19[0xb];
      plVar20[8] = lVar9;
      plVar20[9] = lVar8;
      lVar9 = plVar19[0xc];
      lVar8 = plVar19[0xd];
      plVar20[10] = lVar10;
      plVar20[0xb] = lVar7;
      lVar10 = plVar19[0xe];
      lVar7 = plVar19[0xf];
      plVar20[0xc] = lVar9;
      plVar20[0xd] = lVar8;
      plVar20[0xe] = lVar10;
      plVar20[0xf] = lVar7;
      lVar21 = lVar21 + -1;
      plVar11 = plVar19 + 0x10;
      plVar12 = plVar20 + 0x10;
    } while (lVar21 != 0);
    lVar21 = plVar19[0x11];
    lVar9 = plVar19[0x12];
    lVar10 = plVar19[0x13];
    plVar20[0x10] = plVar19[0x10];
    plVar20[0x11] = lVar21;
    lVar21 = plVar19[0x14];
    lVar7 = plVar19[0x15];
    plVar20[0x12] = lVar9;
    plVar20[0x13] = lVar10;
    lVar9 = plVar19[0x16];
    lVar10 = plVar19[0x17];
    plVar20[0x14] = lVar21;
    plVar20[0x15] = lVar7;
    lVar7 = plVar19[0x18];
    uVar3 = *(undefined4 *)((longlong)plVar19 + 0xc4);
    lVar8 = plVar19[0x19];
    uVar4 = *(undefined4 *)((longlong)plVar19 + 0xcc);
    plVar20[0x16] = lVar9;
    plVar20[0x17] = lVar10;
    lVar9 = plVar19[0x1a];
    uVar5 = *(undefined4 *)((longlong)plVar19 + 0xd4);
    lVar10 = plVar19[0x1b];
    uVar6 = *(undefined4 *)((longlong)plVar19 + 0xdc);
    lVar21 = plVar19[0x1c];
    *(int *)(plVar20 + 0x18) = (int)lVar7;
    *(undefined4 *)((longlong)plVar20 + 0xc4) = uVar3;
    *(int *)(plVar20 + 0x19) = (int)lVar8;
    *(undefined4 *)((longlong)plVar20 + 0xcc) = uVar4;
    *(int *)(plVar20 + 0x1a) = (int)lVar9;
    *(undefined4 *)((longlong)plVar20 + 0xd4) = uVar5;
    *(int *)(plVar20 + 0x1b) = (int)lVar10;
    *(undefined4 *)((longlong)plVar20 + 0xdc) = uVar6;
    plVar20[0x1c] = lVar21;
    lVar21 = func_0x00013000a574(alStack_1b8,uStack_1a8);
    if ((lVar21 != -1) && (cVar16 = func_0x00013000a57a(sStack_1a0,0x8000), cVar16 != '\0')) {
      cVar16 = func_0x00013000a57a(sStack_1a0,2);
      if (cVar16 == '\0') {
        if ((sStack_1a0 == 7) || (sStack_1a0 == 0xd)) goto code_r0x000130004f80;
      }
      else {
        if (cStack_18f == '\a') {
          uVar22 = alStack_1b8[0] * 0x10 + lStack_180;
          uVar26 = *(ulonglong *)(*(longlong *)(param_1 + 0x20) + 0x10);
          uVar18 = uVar22;
          if (uVar22 == uVar26) {
            uVar18 = 0xffffffffffffffff;
          }
          uVar26 = uVar26 & uVar22;
          if (uVar18 == 0xffffffffffffffff) {
            uVar26 = uVar22;
          }
        }
        else {
          uVar24 = func_0x00013000a4ba(*(undefined8 *)(param_1 + 0xf8),uStack_1a8,0x143);
          uVar26 = func_0x00013000a4c6(uVar24);
        }
        cVar16 = func_0x00013000a538(uVar26);
        if (cVar16 != '\0') goto code_r0x000130004f80;
      }
      *(undefined4 *)(param_1 + 0xc60) = 0;
    }
  }
code_r0x000130004f80:
  cVar16 = func_0x00013000a4b4(10,0x1000);
  if (((cVar16 != '\0') && (iVar17 = func_0x00013000a586(), iVar17 == 0x28)) &&
     (FUN_130007610(param_1,param_2), *(int *)(param_1 + 0xc60) == 0)) {
    func_0x00013000a59e(param_2[2]);
  }
  uVar1 = *(ushort *)(param_2 + 3);
  if (((uVar1 == 0x23) ||
      ((uVar1 < 0x25 && ((0x1000000a00U >> ((ulonglong)uVar1 & 0x3f) & 1) != 0)))) ||
     (uVar1 == 0x9d)) {
    auStack_1c8[0] = 0xffffffffffffffff;
    plVar11 = param_2;
    plVar12 = alStack_1b8;
    do {
      plVar20 = plVar12;
      plVar19 = plVar11;
      lVar21 = plVar19[1];
      lVar9 = plVar19[2];
      lVar10 = plVar19[3];
      *plVar20 = *plVar19;
      plVar20[1] = lVar21;
      lVar21 = plVar19[4];
      lVar7 = plVar19[5];
      plVar20[2] = lVar9;
      plVar20[3] = lVar10;
      lVar9 = plVar19[6];
      lVar10 = plVar19[7];
      plVar20[4] = lVar21;
      plVar20[5] = lVar7;
      lVar21 = plVar19[8];
      lVar7 = plVar19[9];
      plVar20[6] = lVar9;
      plVar20[7] = lVar10;
      lVar9 = plVar19[10];
      lVar10 = plVar19[0xb];
      plVar20[8] = lVar21;
      plVar20[9] = lVar7;
      lVar21 = plVar19[0xc];
      lVar7 = plVar19[0xd];
      plVar20[10] = lVar9;
      plVar20[0xb] = lVar10;
      lVar9 = plVar19[0xe];
      lVar10 = plVar19[0xf];
      plVar20[0xc] = lVar21;
      plVar20[0xd] = lVar7;
      plVar20[0xe] = lVar9;
      plVar20[0xf] = lVar10;
      lVar23 = lVar23 + -1;
      plVar11 = plVar19 + 0x10;
      plVar12 = plVar20 + 0x10;
    } while (lVar23 != 0);
    lVar23 = plVar19[0x11];
    uVar2 = *(undefined2 *)((longlong)param_2 + 0x2e);
    lVar21 = plVar19[0x12];
    lVar9 = plVar19[0x13];
    uStack_1d8 = 0;
    plVar20[0x10] = plVar19[0x10];
    plVar20[0x11] = lVar23;
    lVar23 = plVar19[0x14];
    lVar10 = plVar19[0x15];
    plVar20[0x12] = lVar21;
    plVar20[0x13] = lVar9;
    lVar21 = plVar19[0x16];
    lVar9 = plVar19[0x17];
    plVar20[0x14] = lVar23;
    plVar20[0x15] = lVar10;
    lVar10 = plVar19[0x18];
    uVar3 = *(undefined4 *)((longlong)plVar19 + 0xc4);
    lVar7 = plVar19[0x19];
    uVar4 = *(undefined4 *)((longlong)plVar19 + 0xcc);
    plVar20[0x16] = lVar21;
    plVar20[0x17] = lVar9;
    lVar21 = plVar19[0x1a];
    uVar5 = *(undefined4 *)((longlong)plVar19 + 0xd4);
    lVar9 = plVar19[0x1b];
    uVar6 = *(undefined4 *)((longlong)plVar19 + 0xdc);
    lVar23 = plVar19[0x1c];
    *(int *)(plVar20 + 0x18) = (int)lVar10;
    *(undefined4 *)((longlong)plVar20 + 0xc4) = uVar3;
    *(int *)(plVar20 + 0x19) = (int)lVar7;
    *(undefined4 *)((longlong)plVar20 + 0xcc) = uVar4;
    *(int *)(plVar20 + 0x1a) = (int)lVar21;
    *(undefined4 *)((longlong)plVar20 + 0xd4) = uVar5;
    *(int *)(plVar20 + 0x1b) = (int)lVar9;
    *(undefined4 *)((longlong)plVar20 + 0xdc) = uVar6;
    plVar20[0x1c] = lVar23;
    cVar16 = FUN_130005520(param_1,auStack_1c8,alStack_1b8,uVar2);
    if (cVar16 == '\0') {
      func_0x00013000a4c0(*(undefined8 *)(param_1 + 0xf8),param_2[2],0x143);
    }
    else {
      if (((short)param_2[3] == 0xb) || ((short)param_2[3] == 9)) {
        uVar26 = auStack_1c8[0] + 4 + param_2[2] &
                 *(ulonglong *)(*(longlong *)(param_1 + 0x20) + 0x10);
      }
      else {
        uVar26 = auStack_1c8[0];
      }
      cVar16 = func_0x00013000a4f0(uVar26);
      if (cVar16 != '\0') {
        lVar23 = param_2[2];
        auStack_1c8[0] = func_0x00013000a47e(uVar26);
        uStack_1d8 = CONCAT44(uStack_1d8._4_4_,0x143);
        func_0x00013000a478(*(undefined8 *)(param_1 + 0xf8),lVar23,auStack_1c8,8);
        if (((short)param_2[3] == 0x23) || ((short)param_2[3] == 9)) {
          func_0x00013000a53e(param_2[2],uVar26,0x13);
        }
        else {
          func_0x00013000a53e(param_2[2],uVar26,0x11);
          cVar16 = func_0x00013000a57a((short)param_2[3],0x8000);
          if ((cVar16 == '\0') && (cVar16 = func_0x00013000a538(uVar26), cVar16 == '\0')) {
            *(undefined4 *)(param_1 + 0xc60) = 0;
          }
        }
      }
    }
  }
  else if ((*(int *)(param_1 + 0x118) == *(int *)(param_1 + 0x114)) &&
          ((uVar1 == 1 || (uVar1 == 0x5e)))) {
    plVar11 = param_2;
    plVar12 = alStack_1b8;
    do {
      plVar20 = plVar12;
      plVar19 = plVar11;
      lVar21 = plVar19[1];
      lVar9 = plVar19[2];
      lVar10 = plVar19[3];
      *plVar20 = *plVar19;
      plVar20[1] = lVar21;
      lVar21 = plVar19[4];
      lVar7 = plVar19[5];
      plVar20[2] = lVar9;
      plVar20[3] = lVar10;
      lVar9 = plVar19[6];
      lVar10 = plVar19[7];
      plVar20[4] = lVar21;
      plVar20[5] = lVar7;
      lVar21 = plVar19[8];
      lVar7 = plVar19[9];
      plVar20[6] = lVar9;
      plVar20[7] = lVar10;
      lVar9 = plVar19[10];
      lVar10 = plVar19[0xb];
      plVar20[8] = lVar21;
      plVar20[9] = lVar7;
      lVar21 = plVar19[0xc];
      lVar7 = plVar19[0xd];
      plVar20[10] = lVar9;
      plVar20[0xb] = lVar10;
      lVar9 = plVar19[0xe];
      lVar10 = plVar19[0xf];
      plVar20[0xc] = lVar21;
      plVar20[0xd] = lVar7;
      plVar20[0xe] = lVar9;
      plVar20[0xf] = lVar10;
      lVar23 = lVar23 + -1;
      plVar11 = plVar19 + 0x10;
      plVar12 = plVar20 + 0x10;
    } while (lVar23 != 0);
    lVar21 = plVar19[0x11];
    lVar23 = param_2[2];
    lVar9 = plVar19[0x12];
    lVar10 = plVar19[0x13];
    plVar20[0x10] = plVar19[0x10];
    plVar20[0x11] = lVar21;
    lVar21 = plVar19[0x14];
    lVar7 = plVar19[0x15];
    plVar20[0x12] = lVar9;
    plVar20[0x13] = lVar10;
    lVar9 = plVar19[0x16];
    lVar10 = plVar19[0x17];
    plVar20[0x14] = lVar21;
    plVar20[0x15] = lVar7;
    lVar7 = plVar19[0x18];
    uVar3 = *(undefined4 *)((longlong)plVar19 + 0xc4);
    lVar8 = plVar19[0x19];
    uVar4 = *(undefined4 *)((longlong)plVar19 + 0xcc);
    plVar20[0x16] = lVar9;
    plVar20[0x17] = lVar10;
    lVar9 = plVar19[0x1a];
    uVar5 = *(undefined4 *)((longlong)plVar19 + 0xd4);
    lVar10 = plVar19[0x1b];
    uVar6 = *(undefined4 *)((longlong)plVar19 + 0xdc);
    lVar21 = plVar19[0x1c];
    *(int *)(plVar20 + 0x18) = (int)lVar7;
    *(undefined4 *)((longlong)plVar20 + 0xc4) = uVar3;
    *(int *)(plVar20 + 0x19) = (int)lVar8;
    *(undefined4 *)((longlong)plVar20 + 0xcc) = uVar4;
    *(int *)(plVar20 + 0x1a) = (int)lVar9;
    *(undefined4 *)((longlong)plVar20 + 0xd4) = uVar5;
    *(int *)(plVar20 + 0x1b) = (int)lVar10;
    *(undefined4 *)((longlong)plVar20 + 0xdc) = uVar6;
    plVar20[0x1c] = lVar21;
    lVar23 = func_0x00013000a574(alStack_1b8,lVar23);
    if ((((lVar23 != -1) && (sStack_1a0 == 0xa0)) && (cStack_167 == '\x01')) &&
       (sStack_162 == *(short *)((longlong)param_2 + 0x56))) {
      uStack_1d0 = 0;
      uStack_1d8 = *(ulonglong *)(*(longlong *)(param_1 + 0x20) + 0x10) & uStack_188;
      uVar24 = 0x182;
      if ((short)param_2[3] != 0x5e) {
        uVar24 = 0x82;
      }
      func_0x00013000a592(param_2[2],0,uVar24,0xffffffffffffffff);
    }
  }
  if (*(int *)(param_1 + 0xc60) != 0) {
    func_0x00013000a53e(param_2[2],(ulonglong)*(ushort *)((longlong)param_2 + 0x1a) + param_2[2],
                        0x15);
  }
  FUN_13000a830(uStack_48 ^ (ulonglong)auStack_1f8);
  return;
}

