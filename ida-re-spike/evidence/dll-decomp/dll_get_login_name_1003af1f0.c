// requested: get_login_name
// resolved: get_login_name @ 1003af1f0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void get_login_name(longlong *param_1)

{
  longlong lVar1;
  longlong lVar2;
  longlong lVar3;
  char cVar4;
  int iVar5;
  undefined1 auStack_268 [32];
  undefined4 auStack_248 [2];
  longlong lStack_240;
  longlong lStack_238;
  longlong lStack_230;
  undefined1 auStack_228 [528];
  ulonglong uStack_18;
  
                    /* 0x3af1f0  682  get_login_name */
  uStack_18 = _DAT_101fb7140 ^ (ulonglong)auStack_268;
  auStack_248[0] = 0x101;
  iVar5 = GetUserNameW(auStack_228,auStack_248);
  if (iVar5 != 0) {
    lStack_240 = 0;
    lStack_238 = 0;
    lStack_230 = 0;
    cVar4 = utf16_utf8(&lStack_240,auStack_228,auStack_248[0]);
    if (cVar4 != '\0') {
      lVar1 = *param_1;
      lVar2 = param_1[1];
      lVar3 = param_1[2];
      *param_1 = lStack_240;
      param_1[1] = lStack_238;
      param_1[2] = lStack_230;
      lStack_240 = lVar1;
      lStack_238 = lVar2;
      lStack_230 = lVar3;
    }
    if (lStack_240 != 0) {
      lStack_238 = 0;
      func_0x0001003afc60(lStack_240);
    }
  }
  FUN_1015efaf0(uStack_18 ^ (ulonglong)auStack_268);
  return;
}

