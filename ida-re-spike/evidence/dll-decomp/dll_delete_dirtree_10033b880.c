// requested: delete_dirtree
// resolved: delete_dirtree @ 10033b880


void delete_dirtree(undefined8 *param_1)

{
                    /* 0x33b880  314  delete_dirtree */
  if (param_1 == (undefined8 *)0x0) {
    return;
  }
                    /* WARNING: Could not recover jumptable at 0x00010033b88d. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  (**(code **)*param_1)(param_1,1);
  return;
}

