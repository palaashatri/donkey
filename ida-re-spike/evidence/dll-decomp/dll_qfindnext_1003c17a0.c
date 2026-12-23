// requested: qfindnext
// resolved: qfindnext @ 1003c17a0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void qfindnext(byte *param_1)

{
  int iVar1;
  undefined1 auStack_268 [32];
  undefined1 auStack_248 [560];
  ulonglong uStack_18;
  
  uStack_18 = _DAT_101fb7140 ^ (ulonglong)auStack_268;
  do {
    iVar1 = _wfindnext64(*(undefined8 *)(param_1 + 0x248),auStack_248);
    if ((iVar1 != 0) || (FUN_1003c1550(param_1,auStack_248), (param_1[0x250] & 0x10) != 0)) break;
  } while ((*param_1 & 0x10) != 0);
  FUN_1015efaf0(uStack_18 ^ (ulonglong)auStack_268);
  return;
}

