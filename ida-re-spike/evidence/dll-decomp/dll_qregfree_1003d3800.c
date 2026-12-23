// requested: qregfree
// resolved: qregfree @ 1003d3800


void qregfree(longlong param_1)

{
  undefined8 uVar1;
  
                    /* 0x3d3800  1414  qregfree */
  uVar1 = *(undefined8 *)(param_1 + 0x18);
  FUN_1004079a0(uVar1);
                    /* WARNING: Could not recover jumptable at 0x0001003afc60. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  free(uVar1);
  return;
}

