// requested: qgetcwd
// resolved: qgetcwd @ 1003b4ba0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void qgetcwd(undefined8 param_1,longlong param_2)

{
  code *pcVar1;
  char cVar2;
  longlong lVar3;
  undefined4 *puVar4;
  undefined8 uVar5;
  ulonglong uVar6;
  undefined *puVar7;
  undefined1 auStack_268 [32];
  undefined *puStack_248;
  longlong lStack_240;
  undefined8 uStack_238;
  undefined1 auStack_228 [528];
  ulonglong uStack_18;
  
                    /* 0x3b4ba0  1375  qgetcwd */
  uStack_18 = _DAT_101fb7140 ^ (ulonglong)auStack_268;
  lVar3 = _wgetcwd(auStack_228,0x104);
  if (lVar3 != 0) {
    puStack_248 = (undefined *)0x0;
    lStack_240 = 0;
    uStack_238 = 0;
    cVar2 = utf16_utf8(&puStack_248,auStack_228,0xffffffff);
    if (cVar2 == '\0') {
      puVar4 = (undefined4 *)_errno();
      *puVar4 = 0x2a;
    }
    else {
      uVar6 = lStack_240 - 1;
      if (lStack_240 == 0) {
        uVar6 = 0;
      }
      if (uVar6 < param_2 - 1U) {
        puVar7 = &UNK_10198c24b;
        if (lStack_240 != 0) {
          puVar7 = puStack_248;
        }
        qustrncpy(param_1,puVar7,param_2);
        if (puStack_248 != (undefined *)0x0) {
          lStack_240 = 0;
          qfree();
        }
        FUN_1015efaf0(uStack_18 ^ (ulonglong)auStack_268);
        return;
      }
      puVar4 = (undefined4 *)_errno();
      *puVar4 = 0x22;
    }
    FUN_10002a820(&puStack_248);
  }
  uVar5 = qerrstr(0xffffffff);
  FUN_10004a6a0(&UNK_1019c7f50,uVar5);
  pcVar1 = (code *)swi(3);
  (*pcVar1)();
  return;
}

