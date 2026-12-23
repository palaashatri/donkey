// requested: qfputs
// resolved: qfputs @ 1003bba50


undefined8 qfputs(undefined8 param_1,longlong param_2)

{
  undefined4 *puVar1;
  undefined8 uVar2;
  
                    /* 0x3bba50  1366  qfputs */
  if (param_2 == 0) {
    func_0x0001003b4090(1);
    puVar1 = (undefined4 *)_errno();
    *puVar1 = 9;
    func_0x0001003b4090(1);
    return 0xffffffff;
  }
                    /* WARNING: Could not recover jumptable at 0x0001003bba87. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  uVar2 = fputs();
  return uVar2;
}

