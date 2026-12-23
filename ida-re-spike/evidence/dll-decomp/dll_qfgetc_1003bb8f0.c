// requested: qfgetc
// resolved: qfgetc @ 1003bb8f0


undefined8 qfgetc(longlong param_1)

{
  undefined4 *puVar1;
  undefined8 uVar2;
  
                    /* 0x3bb8f0  1355  qfgetc */
  if (param_1 == 0) {
    func_0x0001003b4090(1);
    puVar1 = (undefined4 *)_errno();
    *puVar1 = 9;
    func_0x0001003b4090(1);
    return 0xffffffff;
  }
                    /* WARNING: Could not recover jumptable at 0x0001003bb927. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  uVar2 = fgetc();
  return uVar2;
}

