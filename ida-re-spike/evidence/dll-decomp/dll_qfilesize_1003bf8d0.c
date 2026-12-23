// requested: qfilesize
// resolved: qfilesize @ 1003bf8d0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void qfilesize(longlong param_1)

{
  int iVar1;
  undefined1 auStack_88 [32];
  undefined1 auStack_68 [80];
  ulonglong uStack_18;
  
                    /* 0x3bf8d0  1359  qfilesize */
  uStack_18 = _DAT_101fb7140 ^ (ulonglong)auStack_88;
  if (param_1 != 0) {
    iVar1 = qstat(param_1,auStack_68);
    if (iVar1 == 0) {
      FUN_1015efaf0(uStack_18 ^ (ulonglong)auStack_88);
      return;
    }
  }
  FUN_1015efaf0(uStack_18 ^ (ulonglong)auStack_88);
  return;
}

