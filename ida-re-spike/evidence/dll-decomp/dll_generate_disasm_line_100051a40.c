// requested: generate_disasm_line
// resolved: generate_disasm_line @ 100051a40


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void generate_disasm_line(undefined8 *param_1,undefined8 param_2,ulonglong param_3)

{
  undefined8 uVar1;
  undefined8 uVar2;
  undefined8 uVar3;
  char cVar4;
  undefined1 uVar5;
  short sVar6;
  uint uVar7;
  int iVar8;
  longlong lVar9;
  ulonglong uVar10;
  int iVar11;
  undefined8 *puVar12;
  undefined1 auStack_378 [32];
  undefined8 uStack_358;
  undefined8 uStack_350;
  undefined4 uStack_348;
  undefined8 uStack_340;
  undefined8 *puStack_338;
  ulonglong uStack_330;
  undefined8 uStack_328;
  undefined *apuStack_318 [2];
  undefined8 uStack_308;
  undefined8 **ppuStack_2b8;
  int iStack_2b0;
  undefined8 uStack_2a0;
  undefined8 uStack_290;
  uint uStack_288;
  undefined1 uStack_248;
  int iStack_244;
  int iStack_240;
  longlong lStack_d0;
  undefined8 uStack_c8;
  undefined8 uStack_c0;
  ulonglong uStack_38;
  
                    /* 0x51a40  522  generate_disasm_line */
  lVar9 = lRam0000000101fddb40;
  uStack_38 = _DAT_101fb7140 ^ (ulonglong)auStack_378;
  cVar4 = FUN_100070980(*(undefined8 *)(lRam0000000101fddb40 + 0x668));
  if (cVar4 != '\0') {
    if (((param_3 & 1) == 0) && (uVar7 = func_0x00010007c630(param_2,4), (uVar7 & 0x600) == 0x200))
    {
      param_2 = func_0x00010007e590(param_2);
    }
    uStack_350 = FUN_10006d8f0(*(undefined8 *)(lVar9 + 0x668),param_2,0);
    uStack_340 = 0;
    uStack_348 = 0;
    uStack_358 = param_2;
    FUN_1000b5920(apuStack_318,*(undefined8 *)(lVar9 + 600),lVar9 + 0x380,lVar9 + 0x410);
    uStack_248 = 0;
    uVar7 = uStack_288 & 0xfff3ffff;
    uStack_288 = uVar7 | 1;
    if ((param_3 & 2) != 0) {
      uStack_288 = uVar7 | 3;
    }
    if ((param_3 & 1) != 0) {
      uStack_288 = uStack_288 | 4;
    }
    if ((param_3 & 8) != 0) {
      uStack_288 = uStack_288 | 0x400000;
    }
    puStack_338 = (undefined8 *)0x0;
    uStack_330 = 0;
    uStack_328 = 0;
    ppuStack_2b8 = &puStack_338;
    iStack_2b0 = 0x7fffffff;
    if (iRam0000000101f6cc10 < 0x7fffffff) {
      iStack_2b0 = iRam0000000101f6cc10;
    }
    cVar4 = getinf_flag(0x2c,0x20);
    if (cVar4 != '\0') {
      uStack_2a0 = 0;
      uStack_290 = tag_strlen(&UNK_10198c24b);
    }
    uStack_288 = uStack_288 | 0x400;
    iStack_244 = 0;
    iVar8 = nbits(uStack_308);
    iVar11 = (int)((iVar8 + 7 >> 0x1f & 7U) + iVar8 + 7) >> 3;
    lVar9 = get_ph();
    iVar8 = iVar11 * 2;
    if ((*(uint *)(lVar9 + 8) & 0x100) == 0) {
      iVar8 = iVar11;
    }
    iStack_240 = b2a_width(iVar8,0);
    sVar6 = getinf(0x2f);
    iStack_244 = (iStack_240 + 1) * (int)sVar6;
    uVar10 = getinf(0x30);
    if ((uVar10 & 4) != 0) {
      iStack_244 = iStack_244 + 4;
    }
    *(int *)(*(longlong *)(lRam0000000101fddb40 + 0x640) + 0x28) = (int)uStack_290 + iStack_244;
    uVar5 = segtype(param_2);
    FUN_10004e750(apuStack_318,uVar5);
    if ((uStack_330 != 0) && (param_1 != (undefined8 *)0x0)) {
      uVar1 = *param_1;
      uVar2 = param_1[1];
      uVar3 = param_1[2];
      *param_1 = *puStack_338;
      param_1[1] = puStack_338[1];
      param_1[2] = puStack_338[2];
      *puStack_338 = uVar1;
      puStack_338[1] = uVar2;
      puStack_338[2] = uVar3;
      iVar8 = 1;
      if (1 < uStack_330) {
        uVar10 = 1;
        do {
          FUN_10002e830(param_1,10);
          FUN_10002e780(param_1,puStack_338 + uVar10 * 3);
          iVar8 = iVar8 + 1;
          uVar10 = (ulonglong)iVar8;
        } while (uVar10 < uStack_330);
      }
      if (((param_3 & 4) != 0) && (1 < (ulonglong)param_1[1])) {
        tag_remove(param_1,*param_1,0);
      }
    }
    if (puStack_338 != (undefined8 *)0x0) {
      puVar12 = puStack_338;
      if (uStack_330 != 0) {
        lVar9 = 0;
        uVar10 = uStack_330;
        do {
          if (*(longlong *)(lVar9 + (longlong)puVar12) != 0) {
            *(undefined8 *)(lVar9 + 8 + (longlong)puVar12) = 0;
            func_0x0001003afc60();
            *(undefined8 *)(lVar9 + (longlong)puVar12) = 0;
            *(undefined8 *)(lVar9 + 0x10 + (longlong)puVar12) = 0;
            puVar12 = puStack_338;
          }
          lVar9 = lVar9 + 0x18;
          uVar10 = uVar10 - 1;
        } while (uVar10 != 0);
      }
      uStack_330 = 0;
      func_0x0001003afc60(puVar12);
      puStack_338 = (undefined8 *)0x0;
      uStack_328 = 0;
    }
    apuStack_318[0] = &UNK_10198fa90;
    if (lStack_d0 != 0) {
      uStack_c8 = 0;
      func_0x0001003afc60();
      lStack_d0 = 0;
      uStack_c0 = 0;
    }
    FUN_1000b5a40(apuStack_318);
  }
  FUN_1015efaf0(uStack_38 ^ (ulonglong)auStack_378);
  return;
}

