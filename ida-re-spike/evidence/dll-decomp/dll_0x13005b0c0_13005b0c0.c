// requested: 0x13005b0c0
// resolved: FUN_13005b0c0 @ 13005b0c0


undefined8 FUN_13005b0c0(undefined8 param_1,int param_2)

{
  longlong lVar1;
  undefined8 uVar2;
  
  if (param_2 != 0x59) {
    return 0;
  }
  lVar1 = func_0x0001300612aa(0x6f8);
  uVar2 = 0;
  if (lVar1 != 0) {
    uVar2 = FUN_13005b100(lVar1);
  }
                    /* WARNING: Could not recover jumptable at 0x000130061a5a. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  uVar2 = set_module_data(0x13015c5b8,uVar2);
  return uVar2;
}

