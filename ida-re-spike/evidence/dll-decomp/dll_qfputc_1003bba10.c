// requested: qfputc
// resolved: qfputc @ 1003bba10


undefined8 qfputc(undefined8 param_1,longlong param_2)

{
  undefined4 *puVar1;
  undefined8 uVar2;
  
                    /* 0x3bba10  1365  qfputc */
  if (param_2 == 0) {
    func_0x0001003b4090(1);
    puVar1 = (undefined4 *)_errno();
    *puVar1 = 9;
    func_0x0001003b4090(1);
    return 0xffffffff;
  }
                    /* WARNING: Could not recover jumptable at 0x0001003bba47. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  uVar2 = fputc();
  return uVar2;
}

