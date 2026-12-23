// requested: qtmpdir
// resolved: qtmpdir @ 1003b5050


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void qtmpdir(undefined8 param_1,undefined8 param_2)

{
  char cVar1;
  undefined *puVar2;
  undefined1 auStack_278 [32];
  undefined *puStack_258;
  longlong lStack_250;
  undefined8 uStack_248;
  undefined *puStack_240;
  longlong lStack_238;
  undefined8 uStack_230;
  undefined1 auStack_228 [528];
  ulonglong uStack_18;
  
                    /* 0x3b5050  1454  qtmpdir */
  uStack_18 = _DAT_101fb7140 ^ (ulonglong)auStack_278;
  puStack_240 = (undefined *)0x0;
  lStack_238 = 0;
  uStack_230 = 0;
  cVar1 = qgetenv(&UNK_1019c7f30,&puStack_240);
  if (cVar1 == '\0') {
    GetTempPathW(0x104,auStack_228);
    puStack_258 = (undefined *)0x0;
    lStack_250 = 0;
    uStack_248 = 0;
    utf16_utf8(&puStack_258,auStack_228,0xffffffff);
    puVar2 = &UNK_10198c24b;
    if (lStack_250 != 0) {
      puVar2 = puStack_258;
    }
    qustrncpy(param_1,puVar2,param_2);
    if (puStack_258 != (undefined *)0x0) {
      lStack_250 = 0;
      qfree();
      puStack_258 = (undefined *)0x0;
      uStack_248 = 0;
    }
  }
  else {
    puVar2 = &UNK_10198c24b;
    if (lStack_238 != 0) {
      puVar2 = puStack_240;
    }
    qustrncpy(param_1,puVar2,param_2);
  }
  if (puStack_240 != (undefined *)0x0) {
    lStack_238 = 0;
    qfree();
  }
  FUN_1015efaf0(uStack_18 ^ (ulonglong)auStack_278);
  return;
}

