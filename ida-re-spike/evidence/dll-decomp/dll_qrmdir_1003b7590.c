// requested: qrmdir
// resolved: qrmdir @ 1003b7590


int qrmdir(undefined8 param_1)

{
  int iVar1;
  longlong lStack_28;
  ulonglong uStack_20;
  
                    /* 0x3b7590  1416  qrmdir */
  FUN_1003b6d70(&lStack_28,param_1);
  if (uStack_20 < 2) {
    iVar1 = -1;
  }
  else {
    iVar1 = _wrmdir(lStack_28);
    if (iVar1 != -1) goto code_r0x0001003b75d0;
  }
  func_0x0001003b4090(1);
code_r0x0001003b75d0:
  if (lStack_28 != 0) {
    uStack_20 = 0;
    qfree();
  }
  return iVar1;
}

