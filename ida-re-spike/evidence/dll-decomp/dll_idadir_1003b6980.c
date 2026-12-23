// requested: idadir
// resolved: idadir @ 1003b6980


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void idadir(char *param_1)

{
  char cVar1;
  longlong lVar2;
  longlong lVar3;
  undefined *puVar4;
  undefined1 auStack_298 [32];
  undefined8 uStack_278;
  undefined *puStack_268;
  longlong lStack_260;
  undefined8 uStack_258;
  undefined8 uStack_250;
  longlong alStack_248 [4];
  undefined1 auStack_228 [528];
  ulonglong uStack_18;
  
                    /* 0x3b6980  900  idadir */
  uStack_18 = _DAT_101fb7140 ^ (ulonglong)auStack_298;
  FUN_1003b8650(&uStack_250);
  if (cRam0000000101fe63f0 != '\0') goto code_r0x0001003b6b33;
  alStack_248[0] = 0;
  alStack_248[1] = 0;
  alStack_248[2] = 0;
  if (cRam0000000101f6c590 == '\0') {
code_r0x0001003b6a93:
    GetModuleFileNameW(0,auStack_228,0x104);
    puStack_268 = (undefined *)0x0;
    lStack_260 = 0;
    uStack_258 = 0;
    utf16_utf8(&puStack_268,auStack_228,0xffffffff);
    puVar4 = &UNK_10198c24b;
    if (lStack_260 != 0) {
      puVar4 = puStack_268;
    }
    qstrncpy(0x101fe63f0,puVar4,0x104);
code_r0x0001003b6aec:
    if (puStack_268 != (undefined *)0x0) {
      lStack_260 = 0;
      func_0x0001003afc60();
    }
    cVar1 = qisdir(0x101fe63f0);
    if (cVar1 == '\0') {
      qdirname(0x101fe63f0,0x104,0x101fe63f0);
    }
  }
  else {
    cVar1 = qgetenv(&UNK_101990c98,alStack_248);
    if (cVar1 == '\0') {
      if ((cRam0000000101f6c590 == '\0') || (lVar2 = GetModuleHandleW(&UNK_1019c7f60), lVar2 == 0))
      goto code_r0x0001003b6a93;
      GetModuleFileNameW(lVar2,auStack_228,0x104);
      puStack_268 = (undefined *)0x0;
      lStack_260 = 0;
      uStack_258 = 0;
      utf16_utf8(&puStack_268,auStack_228,0xffffffff);
      puVar4 = &UNK_10198c24b;
      if (lStack_260 != 0) {
        puVar4 = puStack_268;
      }
      qstrncpy(0x101fe63f0,puVar4,0x104);
      goto code_r0x0001003b6aec;
    }
    qstrncpy(0x101fe63f0,alStack_248[0],0x104);
  }
  if (alStack_248[0] != 0) {
    alStack_248[1] = 0;
    func_0x0001003afc60();
  }
code_r0x0001003b6b33:
  if ((param_1 != (char *)0x0) && (*param_1 != '\0')) {
    uStack_278 = 0;
    qmakepath(auStack_228,0x104,0x101fe63f0,param_1);
    lVar2 = func_0x0001003b3c20();
    lVar3 = func_0x0001015f0e20(auStack_228);
    if (lVar3 == 0) {
      *(undefined8 *)(lVar2 + 8) = 0;
    }
    else {
      FUN_10002b4d0(lVar2,auStack_228,lVar3);
    }
  }
  qmutex_unlock(uStack_250);
  FUN_1015efaf0(uStack_18 ^ (ulonglong)auStack_298);
  return;
}

