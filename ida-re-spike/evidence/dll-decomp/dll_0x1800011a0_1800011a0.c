// requested: 0x1800011a0
// resolved: FUN_1800011a0 @ 1800011a0


void FUN_1800011a0(void)

{
  longlong lVar1;
  undefined8 uVar2;
  
  lVar1 = func_0x00018001483e(0xd0);
  uVar2 = 0;
  if (lVar1 != 0) {
    uVar2 = FUN_1800011e0(lVar1);
  }
                    /* WARNING: Could not recover jumptable at 0x00018001489e. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  set_module_data(0x1800201e0,uVar2);
  return;
}

