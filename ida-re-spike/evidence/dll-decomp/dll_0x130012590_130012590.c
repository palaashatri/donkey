// requested: 0x130012590
// resolved: FUN_130012590 @ 130012590


undefined8 FUN_130012590(undefined8 param_1,int param_2)

{
  longlong lVar1;
  undefined8 uVar2;
  
  if (param_2 != 0x59) {
    return 0;
  }
  lVar1 = func_0x00013001a7af(0x200);
  uVar2 = 0;
  if (lVar1 != 0) {
    uVar2 = FUN_1300127c0(lVar1);
  }
                    /* WARNING: Could not recover jumptable at 0x00013001a9bf. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  uVar2 = set_module_data(0x130028220,uVar2);
  return uVar2;
}

