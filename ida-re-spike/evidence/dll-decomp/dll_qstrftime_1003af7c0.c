// requested: qstrftime
// resolved: qstrftime @ 1003af7c0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void qstrftime(undefined8 param_1,undefined8 param_2,undefined8 param_3,longlong param_4)

{
  int iVar1;
  undefined1 auStack_78 [32];
  longlong lStack_58;
  undefined1 auStack_50 [40];
  ulonglong uStack_28;
  
                    /* 0x3af7c0  1434  qstrftime */
  uStack_28 = _DAT_101fb7140 ^ (ulonglong)auStack_78;
  lStack_58 = param_4;
  if ((-1 < param_4) && (iVar1 = _localtime64_s(auStack_50,&lStack_58), iVar1 == 0)) {
    strftime(param_1,param_2,param_3,auStack_50);
  }
  FUN_1015efaf0(uStack_28 ^ (ulonglong)auStack_78);
  return;
}

