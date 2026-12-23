// requested: qisdir
// resolved: qisdir @ 1003b72f0


undefined8 qisdir(undefined8 param_1)

{
  uint uVar1;
  undefined8 uVar2;
  longlong lStack_28;
  ulonglong uStack_20;
  
                    /* 0x3b72f0  1383  qisdir */
  uVar2 = 0;
  FUN_1003b6d70(&lStack_28,param_1);
  if (1 < uStack_20) {
    uVar1 = GetFileAttributesW(lStack_28);
    if ((uVar1 == 0xffffffff) || ((uVar1 & 0x10) == 0)) {
      uVar2 = 0;
    }
    else {
      uVar2 = 1;
    }
  }
  if (lStack_28 != 0) {
    uStack_20 = 0;
    qfree();
  }
  return uVar2;
}

