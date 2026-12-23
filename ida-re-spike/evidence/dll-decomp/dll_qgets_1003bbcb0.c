// requested: qgets
// resolved: qgets @ 1003bbcb0


undefined8 qgets(undefined8 param_1,ulonglong param_2)

{
  code *pcVar1;
  longlong lVar2;
  undefined4 *puVar3;
  undefined8 uVar4;
  
                    /* 0x3bbcb0  1379  qgets */
  lVar2 = __acrt_iob_func(0);
  if ((longlong)param_2 < 0) {
    if (under_debugger == '\0') {
      interr(0x4c9);
      pcVar1 = (code *)swi(3);
      uVar4 = (*pcVar1)();
      return uVar4;
    }
    pcVar1 = (code *)swi(3);
    uVar4 = (*pcVar1)();
    return uVar4;
  }
  if (lVar2 == 0) {
    func_0x0001003b4090(1);
    puVar3 = (undefined4 *)_errno();
    *puVar3 = 9;
    func_0x0001003b4090(1);
    return 0;
  }
                    /* WARNING: Could not recover jumptable at 0x0001003bbd11. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  uVar4 = fgets(param_1,param_2 & 0xffffffff,lVar2);
  return uVar4;
}

