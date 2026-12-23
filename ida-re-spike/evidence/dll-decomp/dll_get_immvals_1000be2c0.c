// requested: get_immvals
// resolved: get_immvals @ 1000be2c0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void get_immvals(undefined8 param_1,longlong param_2,undefined4 param_3,undefined8 param_4,
                undefined8 *param_5)

{
  longlong *plVar1;
  undefined4 uVar2;
  undefined4 uVar3;
  undefined4 uVar4;
  undefined8 uVar5;
  undefined8 *puVar6;
  int iVar7;
  undefined8 *puVar8;
  longlong lVar9;
  undefined8 *puVar10;
  undefined1 auStack_368 [32];
  longlong lStack_348;
  undefined8 uStack_340;
  undefined4 uStack_338;
  undefined8 uStack_330;
  undefined *apuStack_328 [3];
  longlong lStack_310;
  undefined8 uStack_308;
  undefined8 uStack_2e8;
  undefined8 uStack_2d8;
  undefined8 uStack_2d0;
  undefined8 uStack_2c8;
  longlong lStack_2b8;
  undefined8 uStack_2b0;
  undefined8 uStack_2a8;
  uint uStack_298;
  longlong lStack_288;
  undefined8 uStack_280;
  undefined8 uStack_278;
  undefined8 uStack_270;
  undefined8 auStack_248 [45];
  longlong lStack_e0;
  undefined8 uStack_d8;
  undefined8 uStack_d0;
  ulonglong uStack_48;
  
                    /* 0xbe2c0  662  get_immvals */
  uStack_48 = _DAT_101fb7140 ^ (ulonglong)auStack_368;
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  uStack_330 = 0;
  uStack_338 = 0;
  lStack_348 = param_2;
  uStack_340 = param_4;
  FUN_1000b5920(apuStack_328,*(undefined8 *)(*plVar1 + 600),plVar1[2],plVar1[4]);
  if (((uint)param_4 & 0x1ff) == 0xff) {
    uStack_298 = uStack_298 | 0x8000;
  }
  if (((uint)param_4 & 0x600) == 0x600) {
    if ((param_5 == (undefined8 *)0x0) || (param_5[2] != param_2)) {
      iVar7 = FUN_1000b5d00(*(undefined8 *)(lRam0000000101fddb40 + 0x668),auStack_248,param_2,0);
      if (iVar7 == 0) {
        apuStack_328[0] = &UNK_10198fa90;
        if (lStack_e0 != 0) {
          uStack_d8 = 0;
          func_0x0001003afc60();
          lStack_e0 = 0;
          uStack_d0 = 0;
        }
        apuStack_328[0] = &UNK_101995d48;
        uStack_2c8 = 0;
        uStack_270 = 0;
        uStack_2d8 = 0;
        uStack_2d0 = 0;
        uStack_2e8 = 0;
        if (lStack_288 != 0) {
          uStack_280 = 0;
          func_0x0001003afc60();
          lStack_288 = 0;
          uStack_278 = 0;
        }
        if (lStack_2b8 != 0) {
          uStack_2b0 = 0;
          func_0x0001003afc60();
          lStack_2b8 = 0;
          uStack_2a8 = 0;
        }
        if (lStack_310 != 0) {
          uStack_308 = 0;
          func_0x0001003afc60();
        }
        goto code_r0x0001000be639;
      }
      if (param_5 != (undefined8 *)0x0) {
        lVar9 = 2;
        puVar6 = auStack_248;
        do {
          puVar10 = param_5;
          puVar8 = puVar6;
          uVar5 = puVar8[1];
          *puVar10 = *puVar8;
          puVar10[1] = uVar5;
          uVar5 = puVar8[3];
          puVar10[2] = puVar8[2];
          puVar10[3] = uVar5;
          uVar5 = puVar8[5];
          puVar10[4] = puVar8[4];
          puVar10[5] = uVar5;
          uVar5 = puVar8[7];
          puVar10[6] = puVar8[6];
          puVar10[7] = uVar5;
          uVar5 = puVar8[9];
          puVar10[8] = puVar8[8];
          puVar10[9] = uVar5;
          uVar5 = puVar8[0xb];
          puVar10[10] = puVar8[10];
          puVar10[0xb] = uVar5;
          uVar5 = puVar8[0xd];
          puVar10[0xc] = puVar8[0xc];
          puVar10[0xd] = uVar5;
          uVar5 = puVar8[0xf];
          puVar10[0xe] = puVar8[0xe];
          puVar10[0xf] = uVar5;
          lVar9 = lVar9 + -1;
          puVar6 = puVar8 + 0x10;
          param_5 = puVar10 + 0x10;
        } while (lVar9 != 0);
        uVar5 = puVar8[0x11];
        puVar10[0x10] = puVar8[0x10];
        puVar10[0x11] = uVar5;
        uVar5 = puVar8[0x13];
        puVar10[0x12] = puVar8[0x12];
        puVar10[0x13] = uVar5;
        uVar5 = puVar8[0x15];
        puVar10[0x14] = puVar8[0x14];
        puVar10[0x15] = uVar5;
        uVar5 = puVar8[0x17];
        puVar10[0x16] = puVar8[0x16];
        puVar10[0x17] = uVar5;
        uVar2 = *(undefined4 *)((longlong)puVar8 + 0xc4);
        uVar3 = *(undefined4 *)(puVar8 + 0x19);
        uVar4 = *(undefined4 *)((longlong)puVar8 + 0xcc);
        *(undefined4 *)(puVar10 + 0x18) = *(undefined4 *)(puVar8 + 0x18);
        *(undefined4 *)((longlong)puVar10 + 0xc4) = uVar2;
        *(undefined4 *)(puVar10 + 0x19) = uVar3;
        *(undefined4 *)((longlong)puVar10 + 0xcc) = uVar4;
        uVar5 = puVar8[0x1b];
        puVar10[0x1a] = puVar8[0x1a];
        puVar10[0x1b] = uVar5;
        puVar10[0x1c] = puVar8[0x1c];
      }
    }
    else {
      lVar9 = 2;
      puVar6 = auStack_248;
      do {
        puVar10 = param_5;
        puVar8 = puVar6;
        uVar5 = puVar10[1];
        *puVar8 = *puVar10;
        puVar8[1] = uVar5;
        uVar5 = puVar10[3];
        puVar8[2] = puVar10[2];
        puVar8[3] = uVar5;
        uVar5 = puVar10[5];
        puVar8[4] = puVar10[4];
        puVar8[5] = uVar5;
        uVar5 = puVar10[7];
        puVar8[6] = puVar10[6];
        puVar8[7] = uVar5;
        uVar5 = puVar10[9];
        puVar8[8] = puVar10[8];
        puVar8[9] = uVar5;
        uVar5 = puVar10[0xb];
        puVar8[10] = puVar10[10];
        puVar8[0xb] = uVar5;
        uVar5 = puVar10[0xd];
        puVar8[0xc] = puVar10[0xc];
        puVar8[0xd] = uVar5;
        uVar5 = puVar10[0xf];
        puVar8[0xe] = puVar10[0xe];
        puVar8[0xf] = uVar5;
        lVar9 = lVar9 + -1;
        puVar6 = puVar8 + 0x10;
        param_5 = puVar10 + 0x10;
      } while (lVar9 != 0);
      uVar5 = puVar10[0x11];
      puVar8[0x10] = puVar10[0x10];
      puVar8[0x11] = uVar5;
      uVar5 = puVar10[0x13];
      puVar8[0x12] = puVar10[0x12];
      puVar8[0x13] = uVar5;
      uVar5 = puVar10[0x15];
      puVar8[0x14] = puVar10[0x14];
      puVar8[0x15] = uVar5;
      uVar5 = puVar10[0x17];
      puVar8[0x16] = puVar10[0x16];
      puVar8[0x17] = uVar5;
      uVar2 = *(undefined4 *)((longlong)puVar10 + 0xc4);
      uVar3 = *(undefined4 *)(puVar10 + 0x19);
      uVar4 = *(undefined4 *)((longlong)puVar10 + 0xcc);
      *(undefined4 *)(puVar8 + 0x18) = *(undefined4 *)(puVar10 + 0x18);
      *(undefined4 *)((longlong)puVar8 + 0xc4) = uVar2;
      *(undefined4 *)(puVar8 + 0x19) = uVar3;
      *(undefined4 *)((longlong)puVar8 + 0xcc) = uVar4;
      uVar5 = puVar10[0x1b];
      puVar8[0x1a] = puVar10[0x1a];
      puVar8[0x1b] = uVar5;
      puVar8[0x1c] = puVar10[0x1c];
    }
  }
  FUN_1000b8e00(apuStack_328,param_1,param_3);
  apuStack_328[0] = &UNK_10198fa90;
  if (lStack_e0 != 0) {
    uStack_d8 = 0;
    func_0x0001003afc60();
    lStack_e0 = 0;
    uStack_d0 = 0;
  }
  apuStack_328[0] = &UNK_101995d48;
  uStack_2c8 = 0;
  uStack_270 = 0;
  uStack_2d8 = 0;
  uStack_2d0 = 0;
  uStack_2e8 = 0;
  if (lStack_288 != 0) {
    uStack_280 = 0;
    func_0x0001003afc60();
    lStack_288 = 0;
    uStack_278 = 0;
  }
  if (lStack_2b8 != 0) {
    uStack_2b0 = 0;
    func_0x0001003afc60();
    lStack_2b8 = 0;
    uStack_2a8 = 0;
  }
  if (lStack_310 != 0) {
    uStack_308 = 0;
    func_0x0001003afc60();
  }
code_r0x0001000be639:
  FUN_1015efaf0(uStack_48 ^ (ulonglong)auStack_368);
  return;
}

