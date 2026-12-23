// requested: navstack_t_get_stack_entry
// resolved: navstack_t_get_stack_entry @ 100103fe0


ulonglong navstack_t_get_stack_entry(longlong param_1,undefined8 *param_2,uint param_3)

{
  undefined8 *puVar1;
  ulonglong uVar2;
  undefined8 uStackX_10;
  
                    /* 0x103fe0  1142  navstack_t_get_stack_entry */
  puVar1 = *(undefined8 **)(uRam0000000101fddb40 + 0x668);
  uVar2 = uRam0000000101fddb40;
  if ((*(byte *)(param_2 + 1) & 1) == 0) {
    uStackX_10 = *param_2;
    uVar2 = func_0x000100363820(&uStackX_10,*puVar1,1,0x41);
    if ((param_1 != 0) && (param_3 < (uint)uVar2)) {
      uVar2 = FUN_1000f96e0(*puVar1,param_1,*param_2,param_3,0);
      return uVar2;
    }
  }
  return uVar2 & 0xffffffffffffff00;
}

