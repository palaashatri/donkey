// requested: qopen
// resolved: qopen @ 1003b73c0


undefined4 qopen(undefined8 param_1,uint param_2)

{
  undefined4 uVar1;
  int iVar2;
  undefined4 auStackX_10 [6];
  longlong lStack_28;
  ulonglong uStack_20;
  
                    /* 0x3b73c0  1401  qopen */
  FUN_1003b6d70(&lStack_28,param_1);
  if (1 < uStack_20) {
    iVar2 = _wsopen_s(auStackX_10,lStack_28,param_2 & 0xfffffcff | 0x8080,0x10,0x180);
    if (iVar2 == 0) goto code_r0x0001003b7421;
  }
  auStackX_10[0] = 0xffffffff;
  func_0x0001003b4090(1);
code_r0x0001003b7421:
  uVar1 = auStackX_10[0];
  if (lStack_28 != 0) {
    uStack_20 = 0;
    qfree();
  }
  return uVar1;
}

