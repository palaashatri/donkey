// requested: 0x1002081e0
// resolved: FUN_1002081e0 @ 1002081e0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_1002081e0(longlong *param_1,undefined *param_2,char param_3,uint param_4)

{
  code *pcVar1;
  bool bVar2;
  char cVar3;
  int iVar4;
  int iVar5;
  uint uVar6;
  longlong lVar7;
  ulonglong uVar8;
  undefined8 uVar9;
  longlong lVar10;
  undefined *puVar11;
  undefined *puVar12;
  undefined *puVar13;
  ulonglong uVar14;
  undefined1 auStack_3d8 [32];
  ulonglong uStack_3b8;
  ulonglong uStack_3b0;
  longlong *plStack_3a8;
  undefined8 uStack_3a0;
  longlong *plStack_398;
  char cStack_388;
  undefined *puStack_380;
  uint uStack_378;
  undefined *puStack_368;
  longlong lStack_360;
  longlong lStack_350;
  undefined8 uStack_348;
  undefined8 uStack_340;
  undefined1 auStack_338 [24];
  uint uStack_320;
  undefined1 auStack_318 [104];
  longlong lStack_2b0;
  undefined8 uStack_2a8;
  undefined8 uStack_2a0;
  undefined *puStack_288;
  ulonglong uStack_280;
  undefined1 auStack_268 [272];
  undefined1 auStack_158 [272];
  ulonglong uStack_48;
  
  uStack_48 = _DAT_101fb7140 ^ (ulonglong)auStack_3d8;
  puVar13 = &UNK_10198c24b;
  puStack_380 = param_2;
  if (param_2 == (undefined *)0x0) {
    if (*(longlong *)(*param_1 + 0x20) == 0) {
      puStack_380 = &UNK_10198c24b;
    }
    else {
      puStack_380 = *(undefined **)(*param_1 + 0x18);
    }
  }
  puVar12 = puStack_380;
  if (param_1[2] == 0) {
    puVar11 = &UNK_10198c24b;
  }
  else {
    puVar11 = (undefined *)param_1[1];
  }
  cStack_388 = param_3;
  iVar4 = func_0x0001015f0e32(puVar11,puStack_380);
  if ((iVar4 == 0) && (1 < (ulonglong)param_1[5])) {
    if (param_1[7] != 0) {
      qfclose();
    }
    param_1[7] = 0;
    if (param_1[5] == 0) {
      puVar12 = &UNK_10198c24b;
      puStack_380 = &UNK_10198c24b;
    }
    else {
      puVar12 = (undefined *)param_1[4];
      puStack_380 = puVar12;
    }
  }
  FUN_1002093f0(auStack_158,0x104,puVar12,&UNK_1019ab724);
  lVar7 = FUN_100205fe0(param_1);
  puVar11 = &UNK_1019acac4;
  uVar8 = get_free_disk_space(auStack_158);
  uVar14 = uStack_3b0;
  while (uStack_3b0 = uVar8, uStack_3b0 < lVar7 + 0x400U) {
    uStack_3b8 = lVar7 + 0x400U;
    cVar3 = FUN_100205df0(&UNK_1019acad0,puVar11,&UNK_1019ac480,auStack_158);
    if ((cVar3 == '\0') || (batch != '\0')) goto code_r0x000100208368;
    puVar11 = &UNK_1019acb18;
    uVar8 = get_free_disk_space(auStack_158);
    uVar14 = uStack_3b0;
  }
  uStack_3b0 = uVar14;
  FUN_100056c60(&UNK_1019ac490,puVar12);
  set_ida_state(3);
  uVar6 = *(uint *)((longlong)param_1 + 0x104);
  if ((*(char *)((longlong)param_1 + 0x109) == '\0') || ((uVar6 & 4) != 0)) {
    if ((char)param_1[0x21] == '\0') {
      uVar6 = uVar6 | 2;
      *(uint *)((longlong)param_1 + 0x104) = uVar6;
    }
  }
  else {
    *(undefined4 *)((longlong)param_1 + 0x104) = 0;
    uVar6 = 0;
  }
  puVar11 = &UNK_10198c24b;
  if (*(longlong *)(*param_1 + 0x20) != 0) {
    puVar11 = *(undefined **)(*param_1 + 0x18);
  }
  iVar4 = func_0x0001015f0e32(puVar11,puVar12);
  uStack_378 = (uint)(iVar4 != 0) | (param_4 & 0xff) * 2;
  func_0x00010030ec30(&puStack_368,uVar6,0x40);
  func_0x00010030ebf0(auStack_318,1);
  iVar4 = 0;
  do {
    lVar7 = *param_1;
    uVar9 = FUN_1003117e0(iVar4);
    if (*(ulonglong *)(lVar7 + 0x38) < 2) {
      auStack_268[0] = 0;
    }
    else {
      set_file_ext(auStack_268,0x104,*(undefined8 *)(lVar7 + 0x30),uVar9);
    }
    lVar7 = *param_1;
    if (((iVar4 == 0) && (cVar3 = netnode_inited(), cVar3 != '\0')) &&
       (lVar10 = func_0x00010036aa30(lVar7), lVar10 != 0)) {
code_r0x0001002084f8:
      uVar9 = func_0x0001003bf630(lVar10);
      func_0x00010030f430(auStack_318,iVar4,lVar10,uVar9);
    }
    else {
      lVar10 = FUN_10006da40(*(undefined8 *)(lVar7 + 0x668),auStack_268,0);
      if ((lVar10 != 0) ||
         ((cVar3 = qfileexist(auStack_268), cVar3 != '\0' &&
          (lVar10 = open_linput(auStack_268,0), lVar10 != 0)))) {
        if (iVar4 == 4) {
          puVar12 = &UNK_1019b3888;
          uVar14 = func_0x0001015f0e20(&UNK_1019b3888);
          if (0x20 < uVar14) {
            if (under_debugger == '\0') {
              interr(0x5f4);
              pcVar1 = (code *)swi(3);
              (*pcVar1)();
              return;
            }
            pcVar1 = (code *)swi(3);
            (*pcVar1)();
            return;
          }
        }
        else {
          if (iVar4 != 5) goto code_r0x0001002084f8;
          puVar12 = &UNK_101992738;
          uVar14 = 8;
        }
        iVar5 = func_0x0001003bf590(lVar10,&puStack_288);
        qlseek(lVar10,0);
        if (((longlong)iVar5 == uVar14) &&
           (iVar5 = func_0x0001015f0dde(puVar12,&puStack_288), iVar5 == 0))
        goto code_r0x0001002084f8;
      }
      close_linput(lVar10);
      cVar3 = FUN_100311a80(iVar4);
      if (cVar3 == '\0') {
        FUN_10004c210(&UNK_1019ac4b8,auStack_268);
        goto code_r0x0001002087c3;
      }
    }
    iVar4 = iVar4 + 1;
    if (5 < iVar4) {
      lVar7 = *(longlong *)(*param_1 + 0x668);
      iVar4 = 0;
      uVar6 = getinf(3);
      if (((uVar6 >> 10 & 1) != 0) &&
         (cVar3 = *(char *)(lVar7 + 0x231), iVar4 = (int)cVar3, cVar3 == '\0')) {
        iVar4 = 3;
      }
      uStack_320 = (uint)*(byte *)(lVar7 + 0x232);
      plStack_398 = param_1 + 0x1b;
      plStack_3a8 = param_1 + 0xb;
      uStack_3a0 = 0x80;
      uStack_3b0 = CONCAT44(uStack_3b0._4_4_,iVar4);
      uStack_3b8 = 0x10;
      cVar3 = FUN_100312880(&puStack_368,auStack_158,auStack_318,param_1 + 0x1e);
      (*_callui)(0x18,10,0,&callui);
      FUN_1003104f0(auStack_318);
      if (cVar3 == '\0') {
        if (lStack_360 != 0) {
          puVar13 = puStack_368;
        }
        FUN_10004c210(&UNK_10198f5c4,puVar13);
      }
      else {
        FUN_1002e7c00(*param_1,auStack_338,uStack_378);
        puVar12 = puStack_380;
        cVar3 = qfileexist(puStack_380);
        if (cVar3 != '\0') {
          puVar11 = &UNK_10198c24b;
          if (*(longlong *)(*param_1 + 0x20) != 0) {
            puVar11 = *(undefined **)(*param_1 + 0x18);
          }
          FUN_100315800(&puStack_288,puVar11);
          if ((*(byte *)(*param_1 + 0x48) & 4) != 0) {
            FUN_1002093f0(auStack_268,0x104,puVar12,&UNK_1019ac4d4);
            if ((uStack_280 < 2) && (iVar4 = qaccess(puVar12,2), iVar4 == 0)) {
              bVar2 = false;
              iVar4 = qrename(puVar12,auStack_268);
            }
            else {
              bVar2 = true;
              uStack_3b0 = uStack_3b0 & 0xffffffff00000000;
              uStack_3b8 = 0;
              iVar4 = qcopyfile(puVar12,auStack_268,1,0);
            }
            if (iVar4 == 0) {
              *(uint *)(*param_1 + 0x48) = *(uint *)(*param_1 + 0x48) & 0xfffffffb;
            }
            else {
              uVar9 = get_errdesc(auStack_268,0xffffffff);
              puVar11 = &UNK_1019ac4e0;
              if (bVar2) {
                puVar11 = &UNK_1019ac4d8;
              }
              FUN_10004c210(&UNK_1019ac4e8,puVar11,puVar12,uVar9);
            }
          }
          if (1 < uStack_280) {
            puVar11 = &UNK_10198c24b;
            if (*(longlong *)(*param_1 + 0x20) != 0) {
              puVar11 = *(undefined **)(*param_1 + 0x18);
            }
            iVar4 = qrename(puVar11,puStack_288);
            if (iVar4 == 0) {
              if (uStack_280 != 0) {
                puVar13 = puStack_288;
              }
              qtouchfile(puVar13);
            }
            else {
              puVar11 = &UNK_10198c24b;
              if (uStack_280 != 0) {
                puVar11 = puStack_288;
              }
              uVar9 = get_errdesc(puVar11,0xffffffff);
              if (*(longlong *)(*param_1 + 0x20) != 0) {
                puVar13 = *(undefined **)(*param_1 + 0x18);
              }
              FUN_10004c210(&UNK_1019ac4f8,puVar13,uVar9);
            }
          }
          if (puStack_288 != (undefined *)0x0) {
            uStack_280 = 0;
            func_0x0001003afc60();
          }
        }
        cVar3 = FUN_100208d70(auStack_158,puVar12);
        if (cVar3 == '\0') {
          FUN_10004bc80(&UNK_1019ac510,auStack_158);
        }
        else if (cStack_388 != '\0') {
          FUN_100206e20(param_1);
        }
      }
code_r0x0001002087c3:
      FUN_1003104f0(auStack_318);
      if (lStack_2b0 != 0) {
        uStack_2a8 = 0;
        func_0x0001003afc60();
        lStack_2b0 = 0;
        uStack_2a0 = 0;
      }
      if (lStack_350 != 0) {
        uStack_348 = 0;
        func_0x0001003afc60();
        lStack_350 = 0;
        uStack_340 = 0;
      }
      if (puStack_368 != (undefined *)0x0) {
        lStack_360 = 0;
        func_0x0001003afc60();
      }
code_r0x000100208368:
      FUN_1015efaf0(uStack_48 ^ (ulonglong)auStack_3d8);
      return;
    }
  } while( true );
}

