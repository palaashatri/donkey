// requested: navstack_t_stack_size
// resolved: navstack_t_stack_size @ 100104430


undefined8 navstack_t_stack_size(undefined8 *param_1)

{
  undefined8 uVar1;
  undefined8 auStackX_8 [4];
  
                    /* 0x104430  1153  navstack_t_stack_size */
  if ((*(byte *)(param_1 + 1) & 1) == 0) {
    auStackX_8[0] = *param_1;
    uVar1 = func_0x000100363820(auStackX_8,uRam0000000101fddb40,1,0x41);
    return uVar1;
  }
  return 0;
}

