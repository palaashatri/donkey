// requested: qunlink
// resolved: qunlink @ 1003bb560


int qunlink(undefined8 param_1)

{
  int iVar1;
  undefined4 *puVar2;
  longlong lStack_28;
  ulonglong uStack_20;
  
                    /* 0x3bb560  1458  qunlink */
  FUN_1003b6d70(&lStack_28,param_1);
  if (uStack_20 < 2) {
    puVar2 = (undefined4 *)_errno();
    *puVar2 = 0x2a;
    iVar1 = -1;
  }
  else {
    iVar1 = _wunlink(lStack_28);
    if (iVar1 == 0) goto code_r0x0001003bb5ab;
  }
  func_0x0001003b4090(1);
code_r0x0001003bb5ab:
  if (lStack_28 != 0) {
    uStack_20 = 0;
    qfree();
  }
  return iVar1;
}

