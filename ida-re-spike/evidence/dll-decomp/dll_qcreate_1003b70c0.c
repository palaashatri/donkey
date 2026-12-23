// requested: qcreate
// resolved: qcreate @ 1003b70c0


undefined4 qcreate(undefined8 param_1,uint param_2)

{
  undefined4 uVar1;
  int iVar2;
  undefined4 auStackX_10 [6];
  longlong lStack_28;
  ulonglong uStack_20;
  
                    /* 0x3b70c0  1346  qcreate */
  FUN_1003b6d70(&lStack_28,param_1);
  if (1 < uStack_20) {
    iVar2 = _wsopen_s(auStackX_10,lStack_28,0x8382,0x10,param_2 & 0x180);
    if (iVar2 == 0) goto code_r0x0001003b711a;
  }
  auStackX_10[0] = 0xffffffff;
  func_0x0001003b4090(1);
code_r0x0001003b711a:
  uVar1 = auStackX_10[0];
  if (lStack_28 != 0) {
    uStack_20 = 0;
    func_0x0001003afc60();
  }
  return uVar1;
}

