// requested: gen_exe_file
// resolved: gen_exe_file @ 10025da60


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void gen_exe_file(longlong param_1)

{
  ulonglong uVar1;
  code *pcVar2;
  char cVar3;
  int iVar4;
  longlong lVar5;
  longlong lVar6;
  undefined8 uVar7;
  undefined *puVar8;
  longlong lVar9;
  undefined *puVar10;
  ulonglong uVar11;
  int iVar12;
  undefined1 auStack_2a8 [32];
  undefined **ppuStack_288;
  undefined8 uStack_280;
  undefined *puStack_278;
  ulonglong uStack_270;
  ulonglong uStack_268;
  int iStack_260;
  undefined *puStack_258;
  longlong lStack_250;
  undefined *puStack_240;
  longlong lStack_238;
  undefined8 uStack_230;
  undefined8 *puStack_228;
  char acStack_220 [8];
  undefined8 uStack_218;
  undefined8 uStack_210;
  undefined8 uStack_208;
  undefined1 auStack_1f8 [8];
  longlong lStack_1f0;
  undefined1 uStack_1d8;
  undefined8 uStack_1d0;
  undefined8 uStack_1c8;
  undefined8 uStack_1c0;
  longlong alStack_1b8 [10];
  longlong lStack_168;
  longlong lStack_160;
  longlong lStack_158;
  ulonglong uStack_150;
  undefined8 uStack_148;
  undefined1 auStack_140 [260];
  char cStack_3c;
  ulonglong uStack_38;
  
                    /* 0x25da60  513  gen_exe_file */
  uStack_38 = _DAT_101fb7140 ^ (ulonglong)auStack_2a8;
  if (param_1 == 0) {
    FUN_100258e60();
    goto code_r0x00010025df5f;
  }
  iVar4 = getinf(5);
  if (iVar4 == 2) {
    lVar5 = getinf(0x16);
    lVar6 = getinf(0x15);
    iVar4 = qfseek(param_1,0,0);
    if (iVar4 == 0) {
      iVar4 = nbits(lVar6);
      iVar4 = (int)(iVar4 + 7 + (iVar4 + 7 >> 0x1f & 7U)) >> 3;
      iStack_260 = iVar4;
      uVar7 = qalloc(iVar4 << 0x10);
      puStack_228 = puRam0000000101fddb40;
      for (uVar11 = lVar5 - lVar6; 0 < (longlong)uVar11; uVar11 = uVar11 - (longlong)iVar12) {
        iVar12 = (int)uVar11;
        if (0x10000 < uVar11) {
          iVar12 = 0x10000;
        }
        show_auto(lVar6,0);
        lVar9 = (longlong)(iVar12 * iVar4);
        uStack_280 = 0;
        ppuStack_288 = (undefined **)CONCAT44(ppuStack_288._4_4_,1);
        FUN_10006cc30(puStack_228[0xcd],uVar7,lVar9,lVar6);
        lVar5 = qfwrite(param_1,uVar7,lVar9);
        if (lVar5 != lVar9) break;
        lVar6 = lVar6 + iVar12;
        iVar4 = iStack_260;
      }
      func_0x0001003afc60(uVar7);
    }
    goto code_r0x00010025df5f;
  }
  alStack_1b8[0] = 0;
  lStack_168 = 0;
  lStack_160 = 0;
  lStack_158 = 0;
  uStack_150 = 0;
  uStack_148 = 0;
  cStack_3c = '\x01';
  auStack_140[0] = 0;
  FUN_10025c850(auStack_140,0x104);
  cVar3 = FUN_100259690(alStack_1b8,auStack_140);
  if (cVar3 != '\0') {
    FUN_10025c7d0(&puStack_258);
    lVar6 = lStack_168;
    if (lStack_160 == 0) {
      if (*(code **)(lStack_168 + 0x18) != (code *)0x0) {
        puVar8 = &UNK_10198c24b;
        if (lStack_250 != 0) {
          puVar8 = puStack_258;
        }
        iVar4 = (**(code **)(lStack_168 + 0x18))(0,puVar8);
        if (iVar4 != 0) {
          puVar8 = &UNK_10198c24b;
          if (lStack_250 != 0) {
            puVar8 = puStack_258;
          }
          (**(code **)(lVar6 + 0x18))(param_1,puVar8);
        }
      }
    }
    else {
      ppuStack_288 = (undefined **)FUN_100048ec0;
      FUN_1015efb3c(auStack_1f8,0x20,2,&UNK_100049190);
      free_idcv(auStack_1f8);
      auStack_1f8[0] = 8;
      lStack_1f0 = param_1;
      if (lStack_250 == 0) {
        puVar8 = &UNK_10198c24b;
code_r0x00010025dc5d:
        lVar6 = func_0x0001015f0e20(puVar8);
      }
      else {
        puVar8 = puStack_258;
        if (puStack_258 != (undefined *)0x0) goto code_r0x00010025dc5d;
        lVar6 = 0;
      }
      uStack_1d8 = 7;
      puStack_228 = &uStack_1d0;
      uStack_1d0 = 0;
      uStack_1c8 = 0;
      uStack_1c0 = 0;
      if (lVar6 != 0) {
        FUN_10002b4d0(&uStack_1d0,puVar8,lVar6);
      }
      acStack_220[0] = '\x02';
      uStack_210 = 0;
      uStack_208 = 0;
      uStack_218 = 0;
      puStack_240 = (undefined *)0x0;
      lStack_238 = 0;
      uStack_230 = 0;
      if (lStack_160 == 0) {
        if (under_debugger == '\0') {
          interr(0x5e2);
          pcVar2 = (code *)swi(3);
          (*pcVar2)();
          return;
        }
        pcVar2 = (code *)swi(3);
        (*pcVar2)();
        return;
      }
      puStack_278 = (undefined *)0x0;
      uStack_270 = 0;
      uStack_268 = 0;
      puVar8 = &UNK_1019b2880;
      if (1 < uStack_150) {
        lVar6 = uStack_150 - 1;
        if (uStack_150 == 0) {
          lVar6 = 0;
        }
        if (lVar6 == 0) {
          uStack_270 = 0;
        }
        else {
          FUN_10002b4d0(&puStack_278,lStack_158);
        }
        lVar6 = uStack_270 - 1;
        if (uStack_270 == 0) {
          lVar6 = 0;
        }
        uVar11 = lVar6 + 2;
        if (uStack_268 < uVar11) {
          puStack_278 = (undefined *)qvector_reserve(&puStack_278,puStack_278,uVar11,1);
        }
        puStack_278[lVar6] = 0x2e;
        puStack_278[lVar6 + 1] = 0;
        lVar6 = lVar6 + 1;
        if (uVar11 == 0) {
          lVar6 = 0;
        }
        uVar1 = lVar6 + 10;
        if (uStack_268 < uVar1) {
          uStack_270 = uVar11;
          puStack_278 = (undefined *)qvector_reserve(&puStack_278,puStack_278,uVar1,1);
        }
        puStack_278[lVar6 + 9] = 0;
        uStack_270 = uVar1;
        func_0x0001015f0dc6(puStack_278 + lVar6,&UNK_1019b2880,9);
        puVar8 = puStack_278;
      }
      ppuStack_288 = &puStack_240;
      cVar3 = (**(code **)(lStack_160 + 0x38))(acStack_220,puVar8,auStack_1f8,2);
      if (puStack_278 != (undefined *)0x0) {
        uStack_270 = 0;
        func_0x0001003afc60();
      }
      if (cVar3 == '\0') {
        puVar8 = &UNK_10198c24b;
        if (lStack_238 != 0) {
          puVar8 = puStack_240;
        }
        puVar10 = &UNK_10198c24b;
        if (lStack_250 != 0) {
          puVar10 = puStack_258;
        }
        FUN_10004c210(&UNK_1019b2890,puVar10,puVar8);
      }
      if (puStack_240 != (undefined *)0x0) {
        lStack_238 = 0;
        func_0x0001003afc60();
        puStack_240 = (undefined *)0x0;
        uStack_230 = 0;
      }
      free_idcv(acStack_220);
      FUN_1015efbac(auStack_1f8,0x20,2,FUN_100048ec0);
    }
    if (puStack_258 != (undefined *)0x0) {
      lStack_250 = 0;
      func_0x0001003afc60();
    }
  }
  if ((cStack_3c != '\0') && (alStack_1b8[0] != 0)) {
    if ((debug & 0x10) != 0) {
      FUN_10004bc80(&UNK_1019b21d0,auStack_140);
    }
    free_dll(alStack_1b8);
  }
  if (lStack_158 != 0) {
    uStack_150 = 0;
    func_0x0001003afc60();
    lStack_158 = 0;
    uStack_148 = 0;
  }
  if (lStack_160 != 0) {
    *(int *)(lStack_160 + 0xc) = *(int *)(lStack_160 + 0xc) + -1;
  }
code_r0x00010025df5f:
  FUN_1015efaf0(uStack_38 ^ (ulonglong)auStack_2a8);
  return;
}

