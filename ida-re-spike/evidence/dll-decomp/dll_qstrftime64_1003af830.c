// requested: qstrftime64
// resolved: qstrftime64 @ 1003af830


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void qstrftime64(undefined8 param_1,undefined8 param_2,undefined8 param_3,ulonglong param_4)

{
  int iVar1;
  undefined1 auStack_78 [32];
  ulonglong uStack_58;
  undefined1 auStack_50 [40];
  ulonglong uStack_28;
  
                    /* 0x3af830  1435  qstrftime64 */
  uStack_28 = _DAT_101fb7140 ^ (ulonglong)auStack_78;
  uStack_58 = param_4 >> 0x20;
  iVar1 = _localtime64_s(auStack_50,&uStack_58);
  if (iVar1 == 0) {
    strftime(param_1,param_2,param_3,auStack_50);
  }
  FUN_1015efaf0(uStack_28 ^ (ulonglong)auStack_78);
  return;
}

