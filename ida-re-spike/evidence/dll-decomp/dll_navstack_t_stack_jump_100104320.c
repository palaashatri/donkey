// requested: navstack_t_stack_jump
// resolved: navstack_t_stack_jump @ 100104320


void navstack_t_stack_jump(ulonglong *param_1,undefined1 param_2,longlong param_3)

{
  ulonglong uVar1;
  undefined8 uVar2;
  undefined8 *puVar3;
  code *pcVar4;
  uint uVar5;
  int iVar6;
  undefined4 uVar7;
  uint uVar8;
  ulonglong uVar9;
  ulonglong uVar10;
  undefined *puVar11;
  ulonglong uVar12;
  ulonglong uStackX_10;
  undefined1 uStackX_18;
  ulonglong auStack_48 [2];
  
                    /* 0x104320  1150  navstack_t_stack_jump */
  puVar3 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  if ((param_1[1] & 1) == 0) {
    uStackX_10 = *param_1;
    uStackX_18 = param_2;
    uVar5 = func_0x000100363820(&uStackX_10,*puVar3,1,0x41);
    uStackX_10 = *param_1;
    iVar6 = func_0x000100363820(&uStackX_10,*puVar3,0,0x41);
    uVar8 = uVar5;
    if (iVar6 + 1U <= uVar5) {
      uVar8 = iVar6 + 1U;
    }
    uVar12 = (ulonglong)uVar8;
    if (uVar8 < uVar5) {
      uVar9 = (ulonglong)(uVar5 - uVar8);
      uVar10 = uVar12;
      do {
        uVar1 = *param_1;
        uStackX_10 = uVar1;
        func_0x000100363930(&uStackX_10,*puVar3,uVar10,0x53);
        func_0x000100364590(uVar1,uVar10,0x52);
        uVar10 = uVar10 + 1;
        uVar9 = uVar9 - 1;
      } while (uVar9 != 0);
    }
    auStack_48[0] = *param_1;
    uStackX_10 = (ulonglong)(uVar8 + 1);
    uVar10 = 0;
    func_0x0001003639d0(auStack_48,*puVar3,1,&uStackX_10,8,0x41);
    uVar2 = *puVar3;
    if ((param_1[1] & 1) != 0) {
      if (under_debugger == '\0') {
        interr(0x51c);
        pcVar4 = (code *)swi(3);
        (*pcVar4)();
        return;
      }
      pcVar4 = (code *)swi(3);
      (*pcVar4)();
      return;
    }
    uVar10 = uVar10 & 0xffffffff00000000;
    FUN_1000f9820(uVar2,*param_1,uVar12,param_3,uVar10);
    uStackX_10 = *param_1;
    func_0x000100363930(&uStackX_10,uVar2,uVar12,0x52);
    uVar12 = CONCAT71((int7)(uVar10 >> 8),uStackX_18);
    FUN_100101140(puVar3,param_1,0,uVar8,uVar12,1);
    puVar11 = &UNK_10198c24b;
    if (*(longlong *)(param_3 + 0x38) != 0) {
      puVar11 = *(undefined **)(param_3 + 0x30);
    }
    uVar12 = uVar12 & 0xffffffff00000000;
    FUN_1000f9900(*puVar3,*param_1,puVar11,param_3,uVar12);
    if ((param_1[1] & 1) == 0) {
      uStackX_10 = *param_1;
      uVar7 = func_0x000100363820(&uStackX_10,lRam0000000101fddb40,0,0x41);
    }
    else {
      uVar7 = 0;
    }
    if ((param_1[1] & 1) == 0) {
      FUN_1000f9820(lRam0000000101fddb40,*param_1,uVar7,param_3,uVar12 & 0xffffffff00000000);
    }
  }
  return;
}

