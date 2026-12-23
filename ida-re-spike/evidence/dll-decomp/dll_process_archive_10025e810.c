// requested: process_archive
// resolved: process_archive @ 10025e810


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void process_archive(longlong *param_1,undefined8 param_2,longlong *param_3,ushort *param_4,
                    longlong param_5,longlong param_6,undefined **param_7)

{
  ulonglong uVar1;
  code *pcVar2;
  bool bVar3;
  char cVar4;
  int iVar5;
  int iVar6;
  ulonglong uVar7;
  ushort *puVar8;
  longlong lVar9;
  undefined *puVar10;
  undefined *puVar11;
  undefined1 auStack_3a8 [32];
  undefined **ppuStack_388;
  longlong lStack_380;
  undefined **ppuStack_378;
  ushort auStack_368 [4];
  longlong lStack_360;
  longlong lStack_358;
  longlong lStack_350;
  longlong lStack_348;
  longlong lStack_340;
  undefined8 uStack_338;
  undefined *puStack_330;
  ulonglong uStack_328;
  ulonglong uStack_320;
  undefined8 uStack_318;
  undefined *puStack_310;
  longlong lStack_308;
  undefined8 uStack_300;
  char acStack_2f8 [8];
  undefined8 uStack_2f0;
  ulonglong uStack_2e8;
  undefined8 uStack_2e0;
  ushort *puStack_2d8;
  char acStack_2d0 [8];
  undefined8 uStack_2c8;
  longlong lStack_2c0;
  undefined8 uStack_2b8;
  undefined **ppuStack_2b0;
  longlong *plStack_2a8;
  char acStack_2a0 [8];
  undefined8 uStack_298;
  undefined8 uStack_290;
  undefined8 uStack_288;
  undefined8 *puStack_280;
  longlong alStack_278 [10];
  longlong lStack_228;
  longlong lStack_220;
  longlong lStack_218;
  ulonglong uStack_210;
  undefined8 uStack_208;
  undefined1 auStack_200 [260];
  char cStack_fc;
  undefined1 auStack_f8 [8];
  undefined8 uStack_f0;
  undefined1 auStack_d8 [8];
  undefined8 uStack_d0;
  longlong lStack_c8;
  longlong lStack_c0;
  undefined1 auStack_b8 [8];
  undefined8 uStack_b0;
  undefined8 uStack_a8;
  undefined8 uStack_a0;
  undefined1 auStack_98 [8];
  ulonglong uStack_90;
  undefined1 auStack_78 [32];
  ulonglong uStack_58;
  
                    /* 0x25e810  1321  process_archive */
  uStack_58 = _DAT_101fb7140 ^ (ulonglong)auStack_3a8;
  ppuStack_2b0 = param_7;
  if (param_6 == 0) {
    puVar11 = &UNK_10198f3cf;
  }
  else if (*(longlong *)(param_6 + 0x10) == 0) {
    puVar11 = &UNK_10198c24b;
  }
  else {
    puVar11 = *(undefined **)(param_6 + 8);
  }
  puStack_2d8 = param_4;
  plStack_2a8 = param_1;
  if ((debug & 0x10) != 0) {
    FUN_10004bc80(&UNK_1019b2ae0,puVar11);
  }
  puStack_310 = (undefined *)0x0;
  lStack_308 = 0;
  uStack_300 = 0;
  alStack_278[0] = 0;
  lStack_228 = 0;
  lStack_220 = 0;
  lStack_218 = 0;
  uStack_210 = 0;
  uStack_208 = 0;
  cStack_fc = '\x01';
  auStack_200[0] = 0;
  cVar4 = FUN_100259690(alStack_278,puVar11);
  if (cVar4 == '\0') {
    FUN_10002cc20(&puStack_310,&UNK_1019b2b00,puVar11);
  }
  else {
    lStack_348 = 0;
    lStack_340 = 0;
    uStack_338 = 0;
    lStack_360 = 0;
    lStack_358 = 0;
    lStack_350 = 0;
    lVar9 = param_3[1];
    if (lVar9 != 0) {
      lStack_360 = qalloc_or_throw(lVar9);
      lStack_350 = lVar9;
      func_0x0001015f0de4(lStack_360,*param_3,lVar9);
      lStack_358 = lVar9;
    }
    puVar8 = puStack_2d8;
    auStack_368[0] = *puStack_2d8;
    qlseek(param_2,0,0);
    if ((debug & 0x10) != 0) {
      FUN_10004bc80(&UNK_1019b2340,&UNK_1019b2ad0);
    }
    if (lStack_220 == 0) {
      ppuStack_388 = (undefined **)&UNK_10198c24b;
      if (*(longlong *)(param_6 + 0x28) != 0) {
        ppuStack_388 = *(undefined ***)(param_6 + 0x20);
      }
      ppuStack_378 = &puStack_310;
      lStack_380 = param_5;
      iVar6 = (**(code **)(lStack_228 + 0x28))(&lStack_348,param_2,&lStack_360,auStack_368);
      if (iVar6 != 0) {
code_r0x00010025f09d:
        if (iVar6 == 1) {
          if (plStack_2a8 != &lStack_348) {
            lVar9 = lStack_340 + -1;
            if (lStack_340 == 0) {
              lVar9 = 0;
            }
            if (lVar9 == 0) {
              plStack_2a8[1] = 0;
            }
            else {
              FUN_10002b4d0(plStack_2a8,lStack_348);
            }
          }
          if (param_3 != &lStack_360) {
            lVar9 = lStack_358 + -1;
            if (lStack_358 == 0) {
              lVar9 = 0;
            }
            if (lVar9 == 0) {
              param_3[1] = 0;
            }
            else {
              FUN_10002b4d0(param_3,lStack_360);
            }
          }
          *puVar8 = auStack_368[0];
        }
        if (lStack_360 != 0) {
          lStack_358 = 0;
          func_0x0001003afc60();
          lStack_360 = 0;
          lStack_350 = 0;
        }
        if (lStack_348 != 0) {
          lStack_340 = 0;
          func_0x0001003afc60();
          lStack_348 = 0;
          uStack_338 = 0;
        }
        goto code_r0x00010025f14b;
      }
      if (lStack_360 != 0) {
        lStack_358 = 0;
        func_0x0001003afc60();
        lStack_360 = 0;
        lStack_350 = 0;
      }
code_r0x00010025efe0:
      if (lStack_348 != 0) {
        lStack_340 = 0;
        func_0x0001003afc60();
        uStack_338 = 0;
        lStack_348 = 0;
      }
    }
    else {
      ppuStack_388 = (undefined **)FUN_100048ec0;
      FUN_1015efb3c(auStack_f8,0x20,5,&UNK_100049190);
      free_idcv(auStack_f8);
      auStack_f8[0] = 8;
      ppuStack_388 = &puStack_310;
      iVar6 = 1;
      uStack_f0 = param_2;
      cVar4 = (**(code **)(lStack_220 + 0x50))(auStack_f8,&UNK_1019b2420,auStack_f8,1);
      if (cVar4 != '\0') {
        free_idcv(auStack_d8);
        lVar9 = lStack_358;
        auStack_d8[0] = 7;
        uStack_d0 = 0;
        lStack_c8 = 0;
        lStack_c0 = 0;
        if (lStack_358 != 0) {
          uStack_d0 = qalloc_or_throw(lStack_358);
          lStack_c0 = lVar9;
          func_0x0001015f0de4(uStack_d0,lStack_360,lVar9);
          lStack_c8 = lVar9;
        }
        free_idcv(auStack_b8);
        if (param_5 == 0) {
          lVar9 = 0;
        }
        else {
          lVar9 = func_0x0001015f0e20(param_5);
        }
        auStack_b8[0] = 7;
        puStack_280 = &uStack_b0;
        uStack_b0 = 0;
        uStack_a8 = 0;
        uStack_a0 = 0;
        if (lVar9 != 0) {
          FUN_10002b4d0(&uStack_b0,param_5,lVar9);
        }
        uVar7 = (ulonglong)auStack_368[0];
        free_idcv(auStack_98);
        auStack_98[0] = 2;
        uStack_90 = uVar7;
        FUN_100056bf0(auStack_78,param_6 + 0x20);
        acStack_2f8[0] = '\x02';
        uStack_2e8 = 0;
        uStack_2e0 = 0;
        uStack_2f0 = 0;
        if (lStack_220 == 0) {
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
        puStack_330 = (undefined *)0x0;
        uStack_328 = 0;
        uStack_320 = 0;
        puVar10 = &UNK_1019b2ad0;
        if (1 < uStack_210) {
          lVar9 = uStack_210 - 1;
          if (uStack_210 == 0) {
            lVar9 = 0;
          }
          if (lVar9 == 0) {
            uStack_328 = 0;
          }
          else {
            FUN_10002b4d0(&puStack_330,lStack_218);
          }
          lVar9 = uStack_328 - 1;
          if (uStack_328 == 0) {
            lVar9 = 0;
          }
          uVar7 = lVar9 + 2;
          if (uStack_320 < uVar7) {
            puStack_330 = (undefined *)qvector_reserve(&puStack_330,puStack_330,uVar7,1);
          }
          puStack_330[lVar9] = 0x2e;
          puStack_330[lVar9 + 1] = 0;
          lVar9 = lVar9 + 1;
          if (uVar7 == 0) {
            lVar9 = 0;
          }
          uVar1 = lVar9 + 0x10;
          if (uStack_320 < uVar1) {
            uStack_328 = uVar7;
            puStack_330 = (undefined *)qvector_reserve(&puStack_330,puStack_330,uVar1,1);
          }
          puStack_330[lVar9 + 0xf] = 0;
          uStack_328 = uVar1;
          func_0x0001015f0dc6(puStack_330 + lVar9,&UNK_1019b2ad0,0xf);
          puVar10 = puStack_330;
        }
        ppuStack_388 = &puStack_310;
        cVar4 = (**(code **)(lStack_220 + 0x38))(acStack_2f8,puVar10,auStack_f8,5);
        if (puStack_330 != (undefined *)0x0) {
          uStack_328 = 0;
          func_0x0001003afc60();
        }
        if (cVar4 == '\0') {
          free_idcv(acStack_2f8);
          FUN_1015efbac(auStack_f8,0x20,5,FUN_100048ec0);
          if (lStack_360 != 0) {
            lStack_358 = 0;
            func_0x0001003afc60();
            lStack_360 = 0;
            lStack_350 = 0;
          }
        }
        else if (acStack_2f8[0] == '\a') {
          if (uStack_2e8 < 2) {
            iVar6 = -1;
code_r0x00010025eedf:
            free_idcv(acStack_2f8);
            FUN_1015efbac(auStack_f8,0x20,5,FUN_100048ec0);
            puVar8 = puStack_2d8;
            goto code_r0x00010025f09d;
          }
          lVar9 = uStack_2e8 - 1;
          if (uStack_2e8 == 0) {
            lVar9 = 0;
          }
          if (lVar9 == 0) {
            lStack_308 = 0;
          }
          else {
            FUN_10002b4d0(&puStack_310,uStack_2f0);
          }
          free_idcv(acStack_2f8);
          FUN_1015efbac(auStack_f8,0x20,5,FUN_100048ec0);
          if (lStack_360 != 0) {
            lStack_358 = 0;
            func_0x0001003afc60();
            lStack_360 = 0;
            lStack_350 = 0;
          }
        }
        else {
          bVar3 = false;
          if (acStack_2f8[0] == '\x05') {
            acStack_2d0[0] = '\x02';
            lStack_2c0 = 0;
            uStack_2b8 = 0;
            uStack_2c8 = 0;
            puStack_330 = (undefined *)CONCAT71(puStack_330._1_7_,2);
            uStack_320 = 0;
            uStack_318 = 0;
            uStack_328 = 0;
            iVar5 = get_idcv_attr(acStack_2d0,acStack_2f8,&UNK_1019b2b18,0);
            if ((((iVar5 == 0) && (acStack_2d0[0] == '\a')) &&
                (iVar5 = get_idcv_attr(&puStack_330,acStack_2f8,&UNK_1019b2b28,0), iVar5 == 0)) &&
               ((char)puStack_330 == '\a')) {
              bVar3 = true;
              lVar9 = lStack_2c0 + -1;
              if (lStack_2c0 == 0) {
                lVar9 = 0;
              }
              if (lVar9 == 0) {
                lStack_340 = 0;
              }
              else {
                FUN_10002b4d0(&lStack_348,uStack_2c8);
              }
              lVar9 = uStack_320 - 1;
              if (uStack_320 == 0) {
                lVar9 = 0;
              }
              if (lVar9 == 0) {
                lStack_358 = 0;
              }
              else {
                FUN_10002b4d0(&lStack_360,uStack_328);
              }
              acStack_2a0[0] = '\x02';
              uStack_290 = 0;
              uStack_288 = 0;
              uStack_298 = 0;
              iVar5 = get_idcv_attr(acStack_2a0,acStack_2f8,&UNK_1019b2b38,0);
              if ((iVar5 == 0) && (acStack_2a0[0] == '\x02')) {
                auStack_368[0] = (ushort)uStack_298;
              }
              free_idcv(acStack_2a0);
            }
            free_idcv(&puStack_330);
            free_idcv(acStack_2d0);
            if (bVar3) goto code_r0x00010025eedf;
          }
          FUN_10002cc20(&puStack_310,&UNK_1019b2b40,puVar11,&UNK_1019b2ad0);
          free_idcv(acStack_2f8);
          FUN_1015efbac(auStack_f8,0x20,5,FUN_100048ec0);
          if (lStack_360 != 0) {
            lStack_358 = 0;
            func_0x0001003afc60();
            lStack_360 = 0;
            lStack_350 = 0;
          }
        }
        goto code_r0x00010025efe0;
      }
      FUN_1015efbac(auStack_f8,0x20,5,FUN_100048ec0);
      if (lStack_360 != 0) {
        lStack_358 = 0;
        func_0x0001003afc60();
        lStack_360 = 0;
        lStack_350 = 0;
      }
      if (lStack_348 != 0) {
        lStack_340 = 0;
        func_0x0001003afc60();
        lStack_348 = 0;
        uStack_338 = 0;
      }
    }
    param_7 = ppuStack_2b0;
  }
  cVar4 = getinf_flag(0x2d,0x10);
  if (cVar4 != '\0') {
    puVar11 = &UNK_10198c24b;
    if (lStack_308 != 0) {
      puVar11 = puStack_310;
    }
    FUN_10025a150(&UNK_10198f5c4,puVar11);
  }
  puVar11 = &UNK_10198c24b;
  if (lStack_308 != 0) {
    puVar11 = puStack_310;
  }
  FUN_10004c210(&UNK_10198f5c4,puVar11);
  if ((param_7 != (undefined **)0x0) && (param_7 != &puStack_310)) {
    lVar9 = lStack_308 + -1;
    if (lStack_308 == 0) {
      lVar9 = 0;
    }
    if (lVar9 == 0) {
      param_7[1] = (undefined *)0x0;
    }
    else {
      FUN_10002b4d0(param_7,puStack_310);
    }
  }
code_r0x00010025f14b:
  if ((cStack_fc != '\0') && (alStack_278[0] != 0)) {
    if ((debug & 0x10) != 0) {
      FUN_10004bc80(&UNK_1019b21d0,auStack_200);
    }
    free_dll(alStack_278);
  }
  if (lStack_218 != 0) {
    uStack_210 = 0;
    func_0x0001003afc60();
    lStack_218 = 0;
    uStack_208 = 0;
  }
  if (lStack_220 != 0) {
    *(int *)(lStack_220 + 0xc) = *(int *)(lStack_220 + 0xc) + -1;
  }
  if (puStack_310 != (undefined *)0x0) {
    lStack_308 = 0;
    func_0x0001003afc60();
  }
  FUN_1015efaf0(uStack_58 ^ (ulonglong)auStack_3a8);
  return;
}

