// requested: track_value_until_address_jpt
// resolved: track_value_until_address_jpt @ 100148760


undefined8 track_value_until_address_jpt(longlong *param_1,undefined8 *param_2,longlong param_3)

{
  undefined8 *puVar1;
  undefined8 *puVar2;
  code *pcVar3;
  undefined4 uVar4;
  undefined4 uVar5;
  undefined4 uVar6;
  undefined4 uVar7;
  undefined8 uVar8;
  longlong lVar9;
  longlong *plVar10;
  longlong *plVar11;
  char cVar12;
  int iVar13;
  uint uVar14;
  undefined8 uVar15;
  undefined8 *puVar16;
  longlong lVar17;
  longlong *plVar18;
  undefined8 uVar19;
  longlong lVar20;
  longlong *plVar21;
  undefined8 *puStack_258;
  longlong lStack_250;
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
  
  if (param_1[4] == param_3) {
    uVar15 = 1;
  }
  else {
    puStack_258 = (undefined8 *)0x0;
    lStack_250 = 0;
    uStack_248 = 0;
    uStack_240 = 0;
    uStack_238 = 0;
    uStack_230 = 0;
    uStack_228 = 0;
    uStack_220 = 0;
    puVar16 = (undefined8 *)qvector_reserve(&puStack_258,0,1,0x28);
    uVar19 = uStack_248;
    uStack_248 = 0;
    puVar1 = puVar16;
    puVar2 = puStack_258;
    lVar17 = lStack_250;
    while (lVar17 = lVar17 + -1, -1 < lVar17) {
      uVar15 = puVar2[1];
      *puVar1 = *puVar2;
      puVar1[1] = uVar15;
      uVar15 = puVar2[3];
      puVar1[2] = puVar2[2];
      puVar1[3] = uVar15;
      puVar1[4] = puVar2[4];
      puVar2 = puVar2 + 5;
      puVar1 = puVar1 + 5;
    }
    func_0x0001003afc60(puStack_258);
    if (lStack_250 == 0) {
      lVar17 = 0;
      lVar20 = 1;
      do {
        *(undefined8 *)(lVar17 + (longlong)puVar16) = uStack_240;
        ((undefined8 *)(lVar17 + (longlong)puVar16))[1] = uStack_238;
        puVar2 = (undefined8 *)(lVar17 + 0x10 + (longlong)puVar16);
        *puVar2 = uStack_230;
        puVar2[1] = uStack_228;
        *(ulonglong *)(lVar17 + 0x20 + (longlong)puVar16) = CONCAT44(uStack_21c,uStack_220);
        lVar17 = lVar17 + 0x28;
        lVar20 = lVar20 + -1;
      } while (lVar20 != 0);
    }
    lStack_250 = 1;
    uVar8 = param_2[1];
    uVar4 = *(undefined4 *)(param_2 + 2);
    uVar5 = *(undefined4 *)((longlong)param_2 + 0x14);
    uVar6 = *(undefined4 *)(param_2 + 3);
    uVar7 = *(undefined4 *)((longlong)param_2 + 0x1c);
    uVar15 = param_2[4];
    *puVar16 = *param_2;
    puVar16[1] = uVar8;
    *(undefined4 *)(puVar16 + 2) = uVar4;
    *(undefined4 *)((longlong)puVar16 + 0x14) = uVar5;
    *(undefined4 *)(puVar16 + 3) = uVar6;
    *(undefined4 *)((longlong)puVar16 + 0x1c) = uVar7;
    puVar16[4] = uVar15;
    lVar20 = 2;
    lVar17 = 2;
    plVar10 = param_1 + 2;
    plVar11 = alStack_198;
    do {
      plVar21 = plVar11;
      plVar18 = plVar10;
      lVar9 = plVar18[1];
      *plVar21 = *plVar18;
      plVar21[1] = lVar9;
      lVar9 = plVar18[3];
      plVar21[2] = plVar18[2];
      plVar21[3] = lVar9;
      lVar9 = plVar18[5];
      plVar21[4] = plVar18[4];
      plVar21[5] = lVar9;
      lVar9 = plVar18[7];
      plVar21[6] = plVar18[6];
      plVar21[7] = lVar9;
      lVar9 = plVar18[9];
      plVar21[8] = plVar18[8];
      plVar21[9] = lVar9;
      lVar9 = plVar18[0xb];
      plVar21[10] = plVar18[10];
      plVar21[0xb] = lVar9;
      lVar9 = plVar18[0xd];
      plVar21[0xc] = plVar18[0xc];
      plVar21[0xd] = lVar9;
      lVar9 = plVar18[0xf];
      plVar21[0xe] = plVar18[0xe];
      plVar21[0xf] = lVar9;
      lVar17 = lVar17 + -1;
      plVar10 = plVar18 + 0x10;
      plVar11 = plVar21 + 0x10;
    } while (lVar17 != 0);
    lVar17 = plVar18[0x11];
    plVar21[0x10] = plVar18[0x10];
    plVar21[0x11] = lVar17;
    lVar17 = plVar18[0x13];
    plVar21[0x12] = plVar18[0x12];
    plVar21[0x13] = lVar17;
    lVar17 = plVar18[0x15];
    plVar21[0x14] = plVar18[0x14];
    plVar21[0x15] = lVar17;
    lVar17 = plVar18[0x17];
    plVar21[0x16] = plVar18[0x16];
    plVar21[0x17] = lVar17;
    lVar17 = plVar18[0x19];
    plVar21[0x18] = plVar18[0x18];
    plVar21[0x19] = lVar17;
    uVar4 = *(undefined4 *)((longlong)plVar18 + 0xd4);
    lVar17 = plVar18[0x1b];
    uVar5 = *(undefined4 *)((longlong)plVar18 + 0xdc);
    *(int *)(plVar21 + 0x1a) = (int)plVar18[0x1a];
    *(undefined4 *)((longlong)plVar21 + 0xd4) = uVar4;
    *(int *)(plVar21 + 0x1b) = (int)lVar17;
    *(undefined4 *)((longlong)plVar21 + 0xdc) = uVar5;
    plVar21[0x1c] = plVar18[0x1c];
    uVar15 = 0;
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
    puStack_258 = puVar16;
    uStack_248 = uVar19;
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
    if ((lStack_1f8 == 0) && (lStack_1f0 = func_0x000100084630(lStack_1e8), lStack_1f0 == 0)) {
      if (under_debugger == '\0') {
        interr(0x27c7);
        pcVar3 = (code *)swi(3);
        uVar19 = (*pcVar3)();
        return uVar19;
      }
      pcVar3 = (code *)swi(3);
      uVar19 = (*pcVar3)();
      return uVar19;
    }
    pcStack_1b0 = (char *)((longlong)param_1 + 0x299);
    plStack_1a8 = param_1 + 0x54;
    do {
      iVar13 = FUN_100146250(&lStack_218);
      if (*pcStack_1b0 == '\0') {
code_r0x000100147680:
        if (iVar13 == 0) break;
      }
      else if (iVar13 != 0x15) {
        *pcStack_1b0 = '\0';
        goto code_r0x000100147680;
      }
      uVar14 = func_0x00010007c630(lStack_218,4);
      if (((uVar14 & 0x600) != 0x600) || (iVar13 = decode_insn(param_1 + 2,lStack_218), iVar13 == 0)
         ) break;
      lVar17 = lStack_1e0;
      if (lStack_1e0 == -1) {
        lVar17 = lStack_218;
      }
      *plStack_1a8 = lVar17;
      if (param_1[4] == param_3) {
        uVar15 = 1;
        uVar19 = puStack_258[1];
        *param_2 = *puStack_258;
        param_2[1] = uVar19;
        uVar19 = puStack_258[3];
        param_2[2] = puStack_258[2];
        param_2[3] = uVar19;
        param_2[4] = puStack_258[4];
        break;
      }
      cVar12 = (**(code **)(*param_1 + 0x10))(param_1,&puStack_258);
    } while ((cVar12 != '\0') ||
            ((**(code **)(*param_1 + 0x18))(param_1,&puStack_258),
            *(char *)((longlong)puStack_258 + 1) != '\0'));
    plVar10 = alStack_198;
    plVar11 = param_1 + 2;
    do {
      plVar21 = plVar11;
      plVar18 = plVar10;
      lVar17 = plVar18[1];
      *plVar21 = *plVar18;
      plVar21[1] = lVar17;
      lVar17 = plVar18[3];
      plVar21[2] = plVar18[2];
      plVar21[3] = lVar17;
      lVar17 = plVar18[5];
      plVar21[4] = plVar18[4];
      plVar21[5] = lVar17;
      lVar17 = plVar18[7];
      plVar21[6] = plVar18[6];
      plVar21[7] = lVar17;
      lVar17 = plVar18[9];
      plVar21[8] = plVar18[8];
      plVar21[9] = lVar17;
      lVar17 = plVar18[0xb];
      plVar21[10] = plVar18[10];
      plVar21[0xb] = lVar17;
      lVar17 = plVar18[0xd];
      plVar21[0xc] = plVar18[0xc];
      plVar21[0xd] = lVar17;
      lVar17 = plVar18[0xf];
      plVar21[0xe] = plVar18[0xe];
      plVar21[0xf] = lVar17;
      lVar20 = lVar20 + -1;
      plVar10 = plVar18 + 0x10;
      plVar11 = plVar21 + 0x10;
    } while (lVar20 != 0);
    lVar17 = plVar18[0x11];
    plVar21[0x10] = plVar18[0x10];
    plVar21[0x11] = lVar17;
    lVar17 = plVar18[0x13];
    plVar21[0x12] = plVar18[0x12];
    plVar21[0x13] = lVar17;
    lVar17 = plVar18[0x15];
    plVar21[0x14] = plVar18[0x14];
    plVar21[0x15] = lVar17;
    lVar17 = plVar18[0x17];
    plVar21[0x16] = plVar18[0x16];
    plVar21[0x17] = lVar17;
    uVar4 = *(undefined4 *)((longlong)plVar18 + 0xc4);
    lVar17 = plVar18[0x19];
    uVar5 = *(undefined4 *)((longlong)plVar18 + 0xcc);
    *(int *)(plVar21 + 0x18) = (int)plVar18[0x18];
    *(undefined4 *)((longlong)plVar21 + 0xc4) = uVar4;
    *(int *)(plVar21 + 0x19) = (int)lVar17;
    *(undefined4 *)((longlong)plVar21 + 0xcc) = uVar5;
    uVar4 = *(undefined4 *)((longlong)plVar18 + 0xd4);
    lVar17 = plVar18[0x1b];
    uVar5 = *(undefined4 *)((longlong)plVar18 + 0xdc);
    *(int *)(plVar21 + 0x1a) = (int)plVar18[0x1a];
    *(undefined4 *)((longlong)plVar21 + 0xd4) = uVar4;
    *(int *)(plVar21 + 0x1b) = (int)lVar17;
    *(undefined4 *)((longlong)plVar21 + 0xdc) = uVar5;
    plVar21[0x1c] = plVar18[0x1c];
    FUN_100060eb0(alStack_1d0 + 2,alStack_1d0 + 2,*(undefined8 *)(alStack_1d0[2] + 8));
    func_0x0001015ef9d4(alStack_1d0[2],0x48);
    FUN_10002a7c0(alStack_1d0);
    if (puStack_258 != (undefined8 *)0x0) {
      lStack_250 = 0;
      func_0x0001003afc60();
    }
  }
  return uVar15;
}

