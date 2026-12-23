// requested: qchdir
// resolved: qchdir @ 1003b4a40


undefined4 qchdir(undefined8 param_1)

{
  undefined4 uVar1;
  undefined4 *puVar2;
  longlong lStack_28;
  ulonglong uStack_20;
  
                    /* 0x3b4a40  1340  qchdir */
  FUN_1003b6d70(&lStack_28,param_1);
  if (uStack_20 < 2) {
    puVar2 = (undefined4 *)_errno();
    *puVar2 = 0x2a;
    uVar1 = 0xffffffff;
  }
  else {
    uVar1 = _wchdir(lStack_28);
  }
  if (lStack_28 != 0) {
    uStack_20 = 0;
    func_0x0001003afc60();
  }
  return uVar1;
}

