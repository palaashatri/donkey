// requested: navstack_t_set_current
// resolved: navstack_t_set_current @ 100104150


void navstack_t_set_current(undefined8 *param_1,longlong param_2,char param_3)

{
  undefined4 uVar1;
  undefined *puVar2;
  undefined8 uStackX_8;
  
                    /* 0x104150  1146  navstack_t_set_current */
  if (*(longlong *)(param_2 + 0x38) == 0) {
    puVar2 = &UNK_10198c24b;
  }
  else {
    puVar2 = *(undefined **)(param_2 + 0x30);
  }
  FUN_1000f9900(**(undefined8 **)(lRam0000000101fddb40 + 0x668),*param_1,puVar2,param_2,0);
  if (param_3 != '\0') {
    if ((*(byte *)(param_1 + 1) & 1) == 0) {
      uStackX_8 = *param_1;
      uVar1 = func_0x000100363820(&uStackX_8,lRam0000000101fddb40,0,0x41);
    }
    else {
      uVar1 = 0;
    }
    if ((*(byte *)(param_1 + 1) & 1) == 0) {
      FUN_1000f9820(lRam0000000101fddb40,*param_1,uVar1,param_2,0);
    }
  }
  return;
}

