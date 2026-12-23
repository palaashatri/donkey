// requested: get_problem
// resolved: get_problem @ 10011d4a0


ulonglong get_problem(byte param_1,undefined8 param_2)

{
  undefined8 *puVar1;
  int iVar2;
  longlong lVar3;
  ulonglong uVar4;
  
                    /* 0x11d4a0  753  get_problem */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  uVar4 = func_0x000100363890(puVar1 + (ulonglong)param_1 + 0x108,*puVar1,param_2,0x141);
  if (uVar4 != 0xffffffffffffffff) {
    lVar3 = FUN_1001da070(*puVar1,0x1d);
    uVar4 = uVar4 - lVar3;
    if ((*(int *)(puVar1[3] + 0x18) == 4) &&
       ((iVar2 = (int)(uVar4 >> 0x20), iVar2 == -1 || (iVar2 == 1)))) {
      uVar4 = uVar4 & *(ulonglong *)(puVar1[3] + 0x10);
    }
  }
  return uVar4;
}

