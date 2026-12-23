// requested: display_gdl
// resolved: display_gdl @ 10024b710


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void display_gdl(undefined8 param_1)

{
  ulonglong uVar1;
  char cVar2;
  longlong lVar3;
  undefined *puVar4;
  undefined8 uVar5;
  longlong lVar6;
  undefined *puVar7;
  longlong lVar8;
  undefined1 auStack_238 [32];
  undefined8 uStack_218;
  undefined *puStack_208;
  ulonglong uStack_200;
  undefined8 uStack_1f8;
  undefined *puStack_1f0;
  longlong lStack_1e8;
  undefined8 uStack_1e0;
  undefined *puStack_1d8;
  longlong lStack_1d0;
  undefined8 uStack_1c8;
  undefined *puStack_1c0;
  longlong lStack_1b8;
  undefined8 uStack_1b0;
  undefined8 uStack_198;
  undefined4 uStack_190;
  undefined *puStack_188;
  undefined *puStack_180;
  undefined8 uStack_178;
  undefined8 uStack_170;
  undefined8 uStack_168;
  undefined8 uStack_160;
  undefined8 uStack_158;
  undefined8 uStack_150;
  undefined1 auStack_148 [272];
  ulonglong uStack_38;
  
                    /* 0x24b710  372  display_gdl */
  uStack_38 = _DAT_101fb7140 ^ (ulonglong)auStack_238;
  lVar8 = *(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x638);
  lVar6 = lVar8 + 8;
  lVar3 = func_0x0001015f0dd2(lVar6,0x20);
  if (lVar3 == 0) {
    lVar8 = func_0x0001015f0e20(lVar6);
    puVar4 = &UNK_10198f3cf;
  }
  else {
    lVar8 = (lVar3 - lVar8) + -8;
    puVar4 = (undefined *)skip_spaces(lVar3);
  }
  puStack_1f0 = (undefined *)0x0;
  lStack_1e8 = 0;
  uStack_1e0 = 0;
  if (lVar8 != 0) {
    lVar3 = lVar8 + 1;
    if (lVar3 != 0) {
      puStack_1f0 = (undefined *)qvector_reserve(&puStack_1f0,0,lVar3,1);
    }
    lStack_1e8 = lVar3;
    func_0x0001015f0dc6(puStack_1f0,lVar6,lVar8);
    puStack_1f0[lVar8] = 0;
  }
  puVar7 = &UNK_10198c24b;
  if (lStack_1e8 != 0) {
    puVar7 = puStack_1f0;
  }
  auStack_148[0] = 0;
  cVar2 = qisabspath(puVar7);
  if (cVar2 == '\0') {
    uVar5 = idadir(0);
    uStack_218 = 0;
    qmakepath(auStack_148,0x104,uVar5,puVar7);
    cVar2 = qfileexist(auStack_148);
    if ((cVar2 == '\0') && (cVar2 = search_path(auStack_148,0x104,puVar7,0), cVar2 == '\0')) {
      auStack_148[0] = 0;
    }
  }
  else {
    cVar2 = qfileexist(puVar7);
    if (cVar2 != '\0') {
      qstrncpy(auStack_148,puVar7,0x104);
    }
  }
  puStack_208 = (undefined *)0x0;
  uStack_200 = 0;
  uStack_1f8 = 0;
  lVar6 = func_0x0001015f0e20(auStack_148);
  uVar1 = lVar6 + 1;
  puVar7 = (undefined *)0x0;
  if (uVar1 != 0) {
    puVar7 = (undefined *)qvector_reserve(&puStack_208,0,uVar1,1);
    puStack_208 = puVar7;
  }
  uStack_200 = uVar1;
  func_0x0001015f0dc6(puVar7,auStack_148,lVar6);
  puStack_208[lVar6] = 0;
  if (uStack_200 < 2) {
    puVar4 = &UNK_10198c24b;
    if (lStack_1e8 != 0) {
      puVar4 = puStack_1f0;
    }
    FUN_10004c210(&UNK_1019b1280,puVar4);
  }
  else {
    puStack_1c0 = (undefined *)0x0;
    lStack_1b8 = 0;
    uStack_1b0 = 0;
    FUN_10002cc20(&puStack_1c0,&UNK_1019b12c8,puVar4,param_1);
    uStack_190 = 0;
    uStack_178 = _UNK_10198f990;
    uStack_170 = _UNK_10198f998;
    uStack_168 = _UNK_1019a14c0;
    uStack_160 = _UNK_1019a14c8;
    uStack_158 = 0;
    uStack_150 = 0;
    uStack_198 = 0x50;
    puStack_188 = &UNK_10198c24b;
    if (uStack_200 != 0) {
      puStack_188 = puStack_208;
    }
    puStack_180 = &UNK_10198c24b;
    if (lStack_1b8 != 0) {
      puStack_180 = puStack_1c0;
    }
    puStack_1d8 = (undefined *)0x0;
    lStack_1d0 = 0;
    uStack_1c8 = 0;
    lVar6 = launch_process(&uStack_198,&puStack_1d8);
    if (lVar6 == 0) {
      puVar4 = &UNK_10198c24b;
      if (lStack_1d0 != 0) {
        puVar4 = puStack_1d8;
      }
      puVar7 = &UNK_10198c24b;
      if (uStack_200 != 0) {
        puVar7 = puStack_208;
      }
      FUN_10004c210(&UNK_1019b12d0,puVar7,puVar4);
      _errno();
    }
    if (puStack_1d8 != (undefined *)0x0) {
      lStack_1d0 = 0;
      func_0x0001003afc60();
      puStack_1d8 = (undefined *)0x0;
      uStack_1c8 = 0;
    }
    if (puStack_1c0 != (undefined *)0x0) {
      lStack_1b8 = 0;
      func_0x0001003afc60();
      puStack_1c0 = (undefined *)0x0;
      uStack_1b0 = 0;
    }
  }
  if (puStack_208 != (undefined *)0x0) {
    uStack_200 = 0;
    func_0x0001003afc60();
    puStack_208 = (undefined *)0x0;
    uStack_1f8 = 0;
  }
  if (puStack_1f0 != (undefined *)0x0) {
    lStack_1e8 = 0;
    func_0x0001003afc60();
  }
  FUN_1015efaf0(uStack_38 ^ (ulonglong)auStack_238);
  return;
}

