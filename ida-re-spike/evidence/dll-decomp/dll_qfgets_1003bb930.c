// requested: qfgets
// resolved: qfgets @ 1003bb930


undefined8 qfgets(undefined8 param_1,longlong param_2,longlong param_3)

{
  code *pcVar1;
  undefined4 *puVar2;
  undefined8 uVar3;
  
                    /* 0x3bb930  1356  qfgets */
  if (param_2 < 0) {
    if (under_debugger == '\0') {
      interr(0x4c9);
      pcVar1 = (code *)swi(3);
      uVar3 = (*pcVar1)();
      return uVar3;
    }
    pcVar1 = (code *)swi(3);
    uVar3 = (*pcVar1)();
    return uVar3;
  }
  if (param_3 == 0) {
    func_0x0001003b4090(1);
    puVar2 = (undefined4 *)_errno();
    *puVar2 = 9;
    func_0x0001003b4090(1);
    return 0;
  }
                    /* WARNING: Could not recover jumptable at 0x0001003bb969. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  uVar3 = fgets();
  return uVar3;
}

