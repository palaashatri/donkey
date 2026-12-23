// requested: 0x1300223a0
// resolved: FUN_1300223a0 @ 1300223a0


undefined8 FUN_1300223a0(undefined8 param_1,int param_2)

{
  longlong lVar1;
  undefined8 uVar2;
  
  if (param_2 != 0x59) {
    return 0;
  }
  lVar1 = func_0x000130055ba4(0x2b0);
  uVar2 = 0;
  if (lVar1 != 0) {
    uVar2 = FUN_130022440(lVar1);
  }
                    /* WARNING: Could not recover jumptable at 0x000130055f94. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  uVar2 = set_module_data(0x130078fe0,uVar2);
  return uVar2;
}

