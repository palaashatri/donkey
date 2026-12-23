// requested: qgethostname
// resolved: qgethostname @ 1003d2810


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void qgethostname(longlong *param_1)

{
  longlong lVar1;
  longlong lVar2;
  longlong lVar3;
  char cVar4;
  int iVar5;
  undefined1 auStack_268 [32];
  int aiStack_248 [2];
  longlong lStack_240;
  longlong lStack_238;
  longlong lStack_230;
  undefined1 auStack_228 [528];
  ulonglong uStack_18;
  
                    /* 0x3d2810  1377  qgethostname */
  uStack_18 = _DAT_101fb7140 ^ (ulonglong)auStack_268;
  aiStack_248[0] = 0x104;
  lStack_240 = 0;
  lStack_238 = 0;
  lStack_230 = 0;
  iVar5 = GetComputerNameW(auStack_228,aiStack_248);
  if (((iVar5 != 0) && (aiStack_248[0] != 0)) &&
     (cVar4 = utf16_utf8(&lStack_240,auStack_228), cVar4 != '\0')) {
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
    qfree(lStack_240);
  }
  FUN_1015efaf0(uStack_18 ^ (ulonglong)auStack_268);
  return;
}

