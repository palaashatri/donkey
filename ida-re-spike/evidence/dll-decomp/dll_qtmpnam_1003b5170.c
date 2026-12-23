// requested: qtmpnam
// resolved: qtmpnam @ 1003b5170


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void qtmpnam(undefined *param_1,ulonglong param_2)

{
  code *pcVar1;
  char cVar2;
  int iVar3;
  int iVar4;
  longlong lVar5;
  undefined8 uVar6;
  undefined *puVar7;
  ulonglong uVar8;
  undefined *puVar9;
  undefined1 *puVar10;
  undefined1 auStack_2a8 [32];
  undefined8 uStack_288;
  uint auStack_278 [2];
  undefined *puStack_270;
  longlong lStack_268;
  undefined8 uStack_260;
  undefined *puStack_258;
  longlong lStack_250;
  undefined8 uStack_248;
  undefined1 auStack_240 [8];
  undefined1 auStack_238 [528];
  ulonglong uStack_28;
  
                    /* 0x3b5170  1456  qtmpnam */
  uStack_28 = _DAT_101fb7140 ^ (ulonglong)auStack_2a8;
  if (-1 < (longlong)param_2) {
    uVar8 = 0x104;
    if (param_1 != (undefined *)0x0) {
      uVar8 = param_2;
    }
    puVar9 = (undefined *)0x101fe62e0;
    if (param_1 != (undefined *)0x0) {
      puVar9 = param_1;
    }
    puStack_258 = (undefined *)0x0;
    lStack_250 = 0;
    uStack_248 = 0;
    cVar2 = qgetenv(&UNK_1019c7f30,&puStack_258);
    if (cVar2 == '\0') {
      GetTempPathW(0x104,auStack_238);
      puStack_270 = (undefined *)0x0;
      lStack_268 = 0;
      uStack_260 = 0;
      utf16_utf8(&puStack_270,auStack_238,0xffffffff);
      puVar7 = &UNK_10198c24b;
      if (lStack_268 != 0) {
        puVar7 = puStack_270;
      }
      qustrncpy(puVar9,puVar7,uVar8);
      if (puStack_270 != (undefined *)0x0) {
        lStack_268 = 0;
        qfree();
        puStack_270 = (undefined *)0x0;
        uStack_260 = 0;
      }
    }
    else {
      puVar7 = &UNK_10198c24b;
      if (lStack_250 != 0) {
        puVar7 = puStack_258;
      }
      qustrncpy(puVar9,puVar7,uVar8);
    }
    if (puStack_258 != (undefined *)0x0) {
      lStack_250 = 0;
      qfree();
    }
    cVar2 = qisdir(puVar9);
    puVar7 = &UNK_10198f588;
    if (cVar2 != '\0') {
      puVar7 = puVar9;
    }
    uStack_288 = 0;
    qmakepath(puVar9,uVar8,puVar7,&UNK_1019c7f38);
    lVar5 = func_0x0001015f0dd2(puVar9,0);
    if (9 < uVar8) {
      uVar8 = 9;
    }
    puVar10 = (undefined1 *)(lVar5 - uVar8);
    do {
      cVar2 = gen_rand_buf(auStack_278,4);
      if (cVar2 == '\0') {
        uVar6 = qthread_self();
        auStack_278[0] = auStack_278[0] ^ (uint)uVar6;
        qthread_free(uVar6);
      }
      else {
        if (uRam0000000101fe62d8 == 0) {
          iVar3 = _time64(0);
          iVar4 = rand();
          uRam0000000101fe62d8 = (uint)(iVar4 % 1000 + iVar3 * 1000) % 100000;
        }
        else {
          uRam0000000101fe62d8 = uRam0000000101fe62d8 + 1;
        }
        auStack_278[0] = uRam0000000101fe62d8;
      }
      if (auStack_278[0] >> 0x11 != 0) {
        auStack_278[0] = auStack_278[0] & 0x1ffff ^ auStack_278[0] >> 0x11;
      }
      qsnprintf(auStack_240,6,&UNK_1019c7f48);
      lVar5 = func_0x0001015f0e20(auStack_240);
      *puVar10 = auStack_240[lVar5 + -5];
      puVar10[1] = auStack_240[lVar5 + -4];
      puVar10[2] = auStack_240[lVar5 + -3];
      puVar10[3] = auStack_240[lVar5 + -2];
      puVar10[4] = auStack_240[lVar5 + -1];
      cVar2 = qfileexist(puVar9);
    } while (cVar2 != '\0');
    FUN_1015efaf0(uStack_28 ^ (ulonglong)auStack_2a8);
    return;
  }
  if (under_debugger == '\0') {
    interr(0x4c9);
    pcVar1 = (code *)swi(3);
    (*pcVar1)();
    return;
  }
  pcVar1 = (code *)swi(3);
  (*pcVar1)();
  return;
}

