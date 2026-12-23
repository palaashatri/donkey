// requested: navstack_t_set_stack_entry
// resolved: navstack_t_set_stack_entry @ 100104170


void navstack_t_set_stack_entry(undefined8 *param_1,undefined4 param_2,undefined8 param_3)

{
                    /* 0x104170  1147  navstack_t_set_stack_entry */
  if ((*(byte *)(param_1 + 1) & 1) == 0) {
    FUN_1000f9820(uRam0000000101fddb40,*param_1,param_2,param_3,0);
  }
  return;
}

