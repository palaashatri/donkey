// requested: 0x1300191b0
// resolved: FUN_1300191b0 @ 1300191b0


void FUN_1300191b0(longlong param_1,longlong *param_2)

{
  undefined *puVar1;
  
  puVar1 = &DAT_130021ecb;
  if (*(longlong *)(param_1 + 0x90) != 0) {
    puVar1 = *(undefined **)(param_1 + 0x88);
  }
                    /* WARNING: Could not recover jumptable at 0x0001300191d9. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  (**(code **)(*param_2 + 0x168))(param_2,0xb,0,puVar1);
  return;
}

