// requested: navstack_t_stack_clear
// resolved: navstack_t_stack_clear @ 1001041a0


void navstack_t_stack_clear(undefined8 *param_1,longlong param_2)

{
  undefined8 uVar1;
  undefined8 uVar2;
  uint uVar3;
  longlong lVar4;
  ulonglong uVar5;
  undefined8 uStackX_8;
  undefined8 auStackX_18 [2];
  
                    /* 0x1041a0  1148  navstack_t_stack_clear */
  uVar2 = uRam0000000101fddb40;
  if ((*(byte *)(param_1 + 1) & 1) == 0) {
    uStackX_8 = *param_1;
    uVar3 = func_0x000100363820(&uStackX_8,uRam0000000101fddb40,1,0x41);
    if (1 < uVar3) {
      lVar4 = 1;
      uVar5 = (ulonglong)(uVar3 - 1);
      do {
        uVar1 = *param_1;
        uStackX_8 = uVar1;
        func_0x000100363930(&uStackX_8,uVar2,lVar4,0x53);
        func_0x000100364590(uVar1,lVar4,0x52);
        lVar4 = lVar4 + 1;
        uVar5 = uVar5 - 1;
      } while (uVar5 != 0);
    }
    auStackX_18[0] = *param_1;
    uStackX_8 = 1;
    func_0x0001003639d0(auStackX_18,uVar2,1,&uStackX_8,8,0x41);
    auStackX_18[0] = *param_1;
    uStackX_8 = 0;
    uVar5 = 0;
    func_0x0001003639d0(auStackX_18,uVar2,0,&uStackX_8,8,0x41);
    if (*(longlong *)(param_2 + 0x28) != 0) {
      FUN_1000f9820(uRam0000000101fddb40,*param_1,0,param_2,uVar5 & 0xffffffff00000000);
    }
  }
  return;
}

