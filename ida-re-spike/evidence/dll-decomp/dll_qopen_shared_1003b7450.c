// requested: qopen_shared
// resolved: qopen_shared @ 1003b7450


ulonglong qopen_shared(undefined8 param_1,uint param_2,int param_3)

{
  code *pcVar1;
  uint uVar2;
  int iVar3;
  ulonglong uVar4;
  undefined4 uVar5;
  uint auStackX_10 [6];
  longlong lStack_28;
  ulonglong uStack_20;
  
                    /* 0x3b7450  1402  qopen_shared */
  if (param_3 == -1) {
    uVar5 = 0x10;
  }
  else if (param_3 == 0) {
    uVar5 = 0x20;
  }
  else if (param_3 == 1) {
    uVar5 = 0x30;
  }
  else {
    if (param_3 != 2) {
      if (under_debugger == '\0') {
        interr(0x2c3);
        pcVar1 = (code *)swi(3);
        uVar4 = (*pcVar1)();
        return uVar4;
      }
      pcVar1 = (code *)swi(3);
      uVar4 = (*pcVar1)();
      return uVar4;
    }
    uVar5 = 0x40;
  }
  FUN_1003b6d70(&lStack_28,param_1);
  if (1 < uStack_20) {
    iVar3 = _wsopen_s(auStackX_10,lStack_28,param_2 & 0xfffffcff | 0x8080,uVar5,0x180);
    if (iVar3 == 0) goto code_r0x0001003b74e7;
  }
  auStackX_10[0] = 0xffffffff;
  func_0x0001003b4090(1);
code_r0x0001003b74e7:
  uVar2 = auStackX_10[0];
  if (lStack_28 != 0) {
    uStack_20 = 0;
    qfree();
  }
  return (ulonglong)uVar2;
}

