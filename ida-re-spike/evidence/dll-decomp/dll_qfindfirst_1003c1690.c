// requested: qfindfirst
// resolved: qfindfirst @ 1003c1690


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void qfindfirst(undefined8 param_1,byte *param_2,undefined4 param_3)

{
  longlong lVar1;
  undefined1 auStack_288 [32];
  longlong lStack_268;
  ulonglong uStack_260;
  undefined1 auStack_248 [560];
  ulonglong uStack_18;
  
                    /* 0x3c1690  1361  qfindfirst */
  uStack_18 = _DAT_101fb7140 ^ (ulonglong)auStack_288;
  *(undefined4 *)(param_2 + 0x250) = param_3;
  FUN_1003b6d70(&lStack_268,param_1);
  if (uStack_260 < 2) {
    if (lStack_268 != 0) {
      uStack_260 = 0;
      func_0x0001003afc60();
    }
  }
  else {
    lVar1 = _wfindfirst64(lStack_268,auStack_248);
    *(longlong *)(param_2 + 0x248) = lVar1;
    if (lVar1 == -1) {
      if (lStack_268 != 0) {
        uStack_260 = 0;
        func_0x0001003afc60();
      }
    }
    else {
      FUN_1003c1550(param_2,auStack_248);
      if (((param_2[0x250] & 0x10) == 0) && ((*param_2 & 0x10) != 0)) {
        FUN_1003c14d0(param_2);
        if (lStack_268 != 0) {
          uStack_260 = 0;
          func_0x0001003afc60();
        }
      }
      else if (lStack_268 != 0) {
        uStack_260 = 0;
        func_0x0001003afc60();
      }
    }
  }
  FUN_1015efaf0(uStack_18 ^ (ulonglong)auStack_288);
  return;
}

