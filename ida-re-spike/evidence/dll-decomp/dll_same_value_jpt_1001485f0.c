// requested: same_value_jpt
// resolved: same_value_jpt @ 1001485f0


undefined8 same_value_jpt(longlong *param_1,undefined8 *param_2,int param_3)

{
  undefined8 *puVar1;
  undefined8 *puVar2;
  undefined4 *puVar3;
  byte bVar4;
  code *pcVar5;
  undefined4 uVar6;
  undefined4 uVar7;
  undefined4 uVar8;
  undefined4 uVar9;
  undefined8 uVar10;
  undefined8 uVar11;
  undefined8 uVar12;
  ulonglong uVar13;
  longlong *plVar14;
  longlong *plVar15;
  char cVar16;
  byte bVar17;
  int iVar18;
  uint uVar19;
  undefined8 uVar20;
  undefined8 *puVar21;
  longlong lVar22;
  longlong *plVar23;
  longlong *plVar24;
  undefined8 uVar25;
  longlong lVar26;
  longlong *plVar27;
  longlong lVar28;
  longlong lVar29;
  undefined8 *puStack_258;
  ulonglong uStack_250;
  undefined8 uStack_248;
  undefined8 uStack_240;
  undefined8 uStack_238;
  undefined8 uStack_230;
  undefined8 uStack_228;
  undefined4 uStack_220;
  undefined4 uStack_21c;
  longlong lStack_218;
  undefined8 **ppuStack_210;
  longlong *plStack_208;
  undefined1 uStack_200;
  undefined4 uStack_1fc;
  longlong lStack_1f8;
  longlong lStack_1f0;
  longlong lStack_1e8;
  longlong lStack_1e0;
  undefined4 uStack_1d8;
  longlong alStack_1d0 [4];
  char *pcStack_1b0;
  longlong *plStack_1a8;
  longlong alStack_198 [46];
  
  lVar28 = (longlong)param_3 * 0x28;
  cVar16 = FUN_100144490(param_1,param_2,param_1[0x5c] + lVar28);
  if (cVar16 == '\0') {
    puStack_258 = (undefined8 *)0x0;
    uStack_250 = 0;
    uStack_248 = 0;
    uStack_240 = 0;
    uStack_238 = 0;
    uStack_230 = 0;
    uStack_228 = 0;
    uStack_220 = 0;
    lVar29 = 2;
    puVar21 = (undefined8 *)qvector_reserve(&puStack_258,0,2,0x28);
    uVar25 = uStack_248;
    uStack_248 = 0;
    puVar1 = puVar21;
    puVar2 = puStack_258;
    uVar13 = uStack_250;
    while (uVar13 = uVar13 - 1, -1 < (longlong)uVar13) {
      uVar20 = puVar2[1];
      *puVar1 = *puVar2;
      puVar1[1] = uVar20;
      uVar20 = puVar2[3];
      puVar1[2] = puVar2[2];
      puVar1[3] = uVar20;
      puVar1[4] = puVar2[4];
      puVar2 = puVar2 + 5;
      puVar1 = puVar1 + 5;
    }
    qfree(puStack_258);
    if (uStack_250 < 2) {
      lVar22 = uStack_250 * 0x28;
      lVar26 = 2 - uStack_250;
      do {
        *(undefined8 *)(lVar22 + (longlong)puVar21) = uStack_240;
        ((undefined8 *)(lVar22 + (longlong)puVar21))[1] = uStack_238;
        puVar2 = (undefined8 *)(lVar22 + 0x10 + (longlong)puVar21);
        *puVar2 = uStack_230;
        puVar2[1] = uStack_228;
        *(ulonglong *)(lVar22 + 0x20 + (longlong)puVar21) = CONCAT44(uStack_21c,uStack_220);
        lVar22 = lVar22 + 0x28;
        lVar26 = lVar26 + -1;
      } while (lVar26 != 0);
    }
    uStack_250 = 2;
    uVar10 = param_2[1];
    uVar11 = param_2[2];
    uVar12 = param_2[3];
    uVar20 = param_2[4];
    *puVar21 = *param_2;
    puVar21[1] = uVar10;
    puVar21[2] = uVar11;
    puVar21[3] = uVar12;
    puVar21[4] = uVar20;
    lVar22 = param_1[0x5c];
    uVar10 = ((undefined8 *)(lVar28 + lVar22))[1];
    puVar3 = (undefined4 *)(lVar28 + 0x10 + lVar22);
    uVar6 = *puVar3;
    uVar7 = puVar3[1];
    uVar8 = puVar3[2];
    uVar9 = puVar3[3];
    uVar20 = *(undefined8 *)(lVar28 + 0x20 + lVar22);
    puVar21[5] = *(undefined8 *)(lVar28 + lVar22);
    puVar21[6] = uVar10;
    *(undefined4 *)(puVar21 + 7) = uVar6;
    *(undefined4 *)((longlong)puVar21 + 0x3c) = uVar7;
    *(undefined4 *)(puVar21 + 8) = uVar8;
    *(undefined4 *)((longlong)puVar21 + 0x44) = uVar9;
    puVar21[9] = uVar20;
    plVar15 = param_1 + 2;
    lVar28 = 2;
    plVar14 = plVar15;
    plVar24 = alStack_198;
    do {
      plVar27 = plVar24;
      plVar23 = plVar14;
      lVar22 = plVar23[1];
      *plVar27 = *plVar23;
      plVar27[1] = lVar22;
      lVar22 = plVar23[3];
      plVar27[2] = plVar23[2];
      plVar27[3] = lVar22;
      lVar22 = plVar23[5];
      plVar27[4] = plVar23[4];
      plVar27[5] = lVar22;
      lVar22 = plVar23[7];
      plVar27[6] = plVar23[6];
      plVar27[7] = lVar22;
      lVar22 = plVar23[9];
      plVar27[8] = plVar23[8];
      plVar27[9] = lVar22;
      lVar22 = plVar23[0xb];
      plVar27[10] = plVar23[10];
      plVar27[0xb] = lVar22;
      lVar22 = plVar23[0xd];
      plVar27[0xc] = plVar23[0xc];
      plVar27[0xd] = lVar22;
      lVar22 = plVar23[0xf];
      plVar27[0xe] = plVar23[0xe];
      plVar27[0xf] = lVar22;
      lVar28 = lVar28 + -1;
      plVar14 = plVar23 + 0x10;
      plVar24 = plVar27 + 0x10;
    } while (lVar28 != 0);
    lVar28 = plVar23[0x11];
    plVar27[0x10] = plVar23[0x10];
    plVar27[0x11] = lVar28;
    lVar28 = plVar23[0x13];
    plVar27[0x12] = plVar23[0x12];
    plVar27[0x13] = lVar28;
    lVar28 = plVar23[0x15];
    plVar27[0x14] = plVar23[0x14];
    plVar27[0x15] = lVar28;
    lVar28 = plVar23[0x17];
    plVar27[0x16] = plVar23[0x16];
    plVar27[0x17] = lVar28;
    lVar28 = plVar23[0x19];
    plVar27[0x18] = plVar23[0x18];
    plVar27[0x19] = lVar28;
    uVar6 = *(undefined4 *)((longlong)plVar23 + 0xd4);
    lVar28 = plVar23[0x1b];
    uVar7 = *(undefined4 *)((longlong)plVar23 + 0xdc);
    *(int *)(plVar27 + 0x1a) = (int)plVar23[0x1a];
    *(undefined4 *)((longlong)plVar27 + 0xd4) = uVar6;
    *(int *)(plVar27 + 0x1b) = (int)lVar28;
    *(undefined4 *)((longlong)plVar27 + 0xdc) = uVar7;
    plVar27[0x1c] = plVar23[0x1c];
    uVar20 = 0;
    lStack_218 = param_1[4];
    ppuStack_210 = &puStack_258;
    uStack_200 = 0;
    uStack_1fc = 200;
    lStack_1f8 = 0;
    lStack_1f0 = 0;
    lStack_1e0 = -1;
    uStack_1d8 = 0;
    alStack_1d0[0] = 0;
    alStack_1d0[1] = 0;
    puStack_258 = puVar21;
    uStack_248 = uVar25;
    plStack_208 = param_1;
    lStack_1e8 = lStack_218;
    alStack_1d0[0] = FUN_1015ef998(0x30);
    *(longlong *)alStack_1d0[0] = alStack_1d0[0];
    *(longlong *)(alStack_1d0[0] + 8) = alStack_1d0[0];
    *(longlong *)(alStack_1d0[0] + 0x10) = alStack_1d0[0];
    *(undefined2 *)(alStack_1d0[0] + 0x18) = 0x101;
    alStack_1d0[2] = 0;
    alStack_1d0[3] = 0;
    alStack_1d0[2] = FUN_1015ef998(0x48);
    *(longlong *)alStack_1d0[2] = alStack_1d0[2];
    *(longlong *)(alStack_1d0[2] + 8) = alStack_1d0[2];
    *(longlong *)(alStack_1d0[2] + 0x10) = alStack_1d0[2];
    *(undefined2 *)(alStack_1d0[2] + 0x18) = 0x101;
    lStack_1f8 = get_func(lStack_1e8);
    if ((lStack_1f8 == 0) && (lStack_1f0 = getseg(lStack_1e8), lStack_1f0 == 0)) {
      if (under_debugger == '\0') {
        interr(0x27c7);
        pcVar5 = (code *)swi(3);
        uVar25 = (*pcVar5)();
        return uVar25;
      }
      pcVar5 = (code *)swi(3);
      uVar25 = (*pcVar5)();
      return uVar25;
    }
    pcStack_1b0 = (char *)((longlong)param_1 + 0x299);
    plStack_1a8 = param_1 + 0x54;
code_r0x000100147124:
    iVar18 = FUN_100146250(&lStack_218);
    if (*pcStack_1b0 == '\0') {
code_r0x00010014713f:
      if (iVar18 == 0) goto code_r0x00010014723a;
    }
    else if (iVar18 != 0x15) {
      *pcStack_1b0 = '\0';
      goto code_r0x00010014713f;
    }
    uVar19 = get_flags_ex(lStack_218,4);
    if (((uVar19 & 0x600) != 0x600) || (iVar18 = decode_insn(plVar15,lStack_218), iVar18 == 0))
    goto code_r0x00010014723a;
    lVar28 = lStack_1e0;
    if (lStack_1e0 == -1) {
      lVar28 = lStack_218;
    }
    *plStack_1a8 = lVar28;
    cVar16 = (**(code **)(*param_1 + 0x10))(param_1,&puStack_258);
    puVar2 = puStack_258;
    if (cVar16 == '\0') {
      (**(code **)(*param_1 + 0x18))(param_1,&puStack_258);
      if ((*(char *)((longlong)puStack_258 + 1) == '\0') ||
         (*(char *)((longlong)puStack_258 + 0x29) == '\0')) goto code_r0x00010014723a;
      goto code_r0x000100147124;
    }
    cVar16 = (**(code **)(*param_1 + 8))(param_1,puStack_258,puStack_258 + 5);
    if (cVar16 == '\0') goto code_r0x000100147124;
    bVar4 = *(byte *)((longlong)puVar2 + 0x2d);
    bVar17 = *(byte *)((longlong)puVar2 + 5);
    if (bVar17 < 0xfa) {
      if (bVar4 < 0xfa) goto code_r0x0001001471fd;
    }
    else {
      if (0xf9 < bVar4) {
code_r0x0001001471fd:
        if (bVar4 <= bVar17) goto code_r0x000100147237;
      }
      if (((char)param_1[1] == '\0') || (bVar17 != 2)) {
        bVar17 = (**(code **)(*param_1 + 0x20))(param_1,puVar2);
        if (bVar17 < 0xfa) {
          if (0xf9 < bVar4) goto code_r0x000100147237;
        }
        else if (bVar4 < 0xfa) goto code_r0x000100147124;
        if (bVar17 < bVar4) goto code_r0x000100147124;
      }
    }
code_r0x000100147237:
    uVar20 = 1;
code_r0x00010014723a:
    plVar14 = alStack_198;
    do {
      plVar23 = plVar15;
      plVar24 = plVar14;
      lVar28 = plVar24[1];
      *plVar23 = *plVar24;
      plVar23[1] = lVar28;
      lVar28 = plVar24[3];
      plVar23[2] = plVar24[2];
      plVar23[3] = lVar28;
      lVar28 = plVar24[5];
      plVar23[4] = plVar24[4];
      plVar23[5] = lVar28;
      lVar28 = plVar24[7];
      plVar23[6] = plVar24[6];
      plVar23[7] = lVar28;
      lVar28 = plVar24[9];
      plVar23[8] = plVar24[8];
      plVar23[9] = lVar28;
      lVar28 = plVar24[0xb];
      plVar23[10] = plVar24[10];
      plVar23[0xb] = lVar28;
      lVar28 = plVar24[0xd];
      plVar23[0xc] = plVar24[0xc];
      plVar23[0xd] = lVar28;
      lVar28 = plVar24[0xf];
      plVar23[0xe] = plVar24[0xe];
      plVar23[0xf] = lVar28;
      lVar29 = lVar29 + -1;
      plVar14 = plVar24 + 0x10;
      plVar15 = plVar23 + 0x10;
    } while (lVar29 != 0);
    lVar28 = plVar24[0x11];
    plVar23[0x10] = plVar24[0x10];
    plVar23[0x11] = lVar28;
    lVar28 = plVar24[0x13];
    plVar23[0x12] = plVar24[0x12];
    plVar23[0x13] = lVar28;
    lVar28 = plVar24[0x15];
    plVar23[0x14] = plVar24[0x14];
    plVar23[0x15] = lVar28;
    lVar28 = plVar24[0x17];
    plVar23[0x16] = plVar24[0x16];
    plVar23[0x17] = lVar28;
    uVar6 = *(undefined4 *)((longlong)plVar24 + 0xc4);
    lVar28 = plVar24[0x19];
    uVar7 = *(undefined4 *)((longlong)plVar24 + 0xcc);
    *(int *)(plVar23 + 0x18) = (int)plVar24[0x18];
    *(undefined4 *)((longlong)plVar23 + 0xc4) = uVar6;
    *(int *)(plVar23 + 0x19) = (int)lVar28;
    *(undefined4 *)((longlong)plVar23 + 0xcc) = uVar7;
    uVar6 = *(undefined4 *)((longlong)plVar24 + 0xd4);
    lVar28 = plVar24[0x1b];
    uVar7 = *(undefined4 *)((longlong)plVar24 + 0xdc);
    *(int *)(plVar23 + 0x1a) = (int)plVar24[0x1a];
    *(undefined4 *)((longlong)plVar23 + 0xd4) = uVar6;
    *(int *)(plVar23 + 0x1b) = (int)lVar28;
    *(undefined4 *)((longlong)plVar23 + 0xdc) = uVar7;
    plVar23[0x1c] = plVar24[0x1c];
    FUN_100060eb0(alStack_1d0 + 2,alStack_1d0 + 2,*(undefined8 *)(alStack_1d0[2] + 8));
    func_0x0001015ef9d4(alStack_1d0[2],0x48);
    FUN_10002a7c0(alStack_1d0);
    if (puStack_258 != (undefined8 *)0x0) {
      uStack_250 = 0;
      qfree();
    }
  }
  else {
    uVar20 = 1;
  }
  return uVar20;
}

