// requested: get_forced_operand
// resolved: get_forced_operand @ 10007c650


undefined8 get_forced_operand(undefined8 param_1,ulonglong param_2,uint param_3)

{
  undefined8 *puVar1;
  longlong lVar2;
  char cVar3;
  int iVar4;
  undefined8 uVar5;
  longlong lVar6;
  undefined8 uVar7;
  
                    /* 0x7c650  625  get_forced_operand */
  uVar7 = 0xffffffffffffffff;
  uVar5 = FUN_10006d8f0(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_2,0);
  cVar3 = is_manual(uVar5,param_3);
  if ((cVar3 != '\0') && ((param_3 & 0xf) < 8)) {
    puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
    if (param_2 != 0xffffffffffffffff) {
      lVar6 = FUN_1001da070(*puVar1,0x1d);
      lVar2 = puVar1[3];
      param_2 = lVar6 + param_2;
      if ((*(int *)(lVar2 + 0x18) == 4) &&
         ((iVar4 = (int)(param_2 >> 0x20), iVar4 == -1 || (iVar4 == 1)))) {
        param_2 = param_2 & *(ulonglong *)(lVar2 + 0x10);
      }
    }
    uVar7 = netnode_qsupstr(param_2,param_1,
                            *(undefined8 *)(&UNK_101992aa0 + (ulonglong)(param_3 & 0xf) * 8),0x53);
  }
  return uVar7;
}

