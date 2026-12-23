// requested: qaccess
// resolved: qaccess @ 1003baef0


int qaccess(undefined8 param_1,undefined4 param_2)

{
  int iVar1;
  undefined4 *puVar2;
  longlong lStack_28;
  ulonglong uStack_20;
  
                    /* 0x3baef0  1334  qaccess */
  FUN_1003b6d70(&lStack_28,param_1);
  if (uStack_20 < 2) {
    puVar2 = (undefined4 *)_errno();
    *puVar2 = 0x2a;
    iVar1 = -1;
  }
  else {
    iVar1 = _waccess(lStack_28,param_2);
    if (iVar1 == 0) goto code_r0x0001003baf3f;
  }
  func_0x0001003b4090(1);
code_r0x0001003baf3f:
  if (lStack_28 != 0) {
    uStack_20 = 0;
    func_0x0001003afc60();
  }
  return iVar1;
}

