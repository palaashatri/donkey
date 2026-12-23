// requested: navstack_t_stack_index
// resolved: navstack_t_stack_index @ 1001042e0


undefined8 navstack_t_stack_index(undefined8 *param_1)

{
  undefined8 uVar1;
  undefined8 auStackX_8 [4];
  
                    /* 0x1042e0  1149  navstack_t_stack_index */
  if ((*(byte *)(param_1 + 1) & 1) == 0) {
    auStackX_8[0] = *param_1;
    uVar1 = func_0x000100363820(auStackX_8,uRam0000000101fddb40,0,0x41);
    return uVar1;
  }
  return 0;
}

