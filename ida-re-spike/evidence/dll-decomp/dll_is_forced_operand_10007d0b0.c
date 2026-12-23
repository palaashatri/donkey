// requested: is_forced_operand
// resolved: is_forced_operand @ 10007d0b0


undefined8 is_forced_operand(ulonglong param_1,uint param_2)

{
  undefined8 *puVar1;
  char cVar2;
  int iVar3;
  undefined8 uVar4;
  longlong lVar5;
  longlong lVar6;
  
                    /* 0x7d0b0  998  is_forced_operand */
  uVar4 = FUN_10006d8f0(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_1,0);
  cVar2 = is_manual(uVar4,param_2);
  if (cVar2 != '\0') {
    uVar4 = FUN_10006d8f0(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_1,0);
    cVar2 = is_manual(uVar4,param_2);
    if ((cVar2 != '\0') && ((param_2 & 0xf) < 8)) {
      puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
      if (param_1 != 0xffffffffffffffff) {
        lVar5 = FUN_1001da070(*puVar1,0x1d);
        lVar6 = puVar1[3];
        param_1 = lVar5 + param_1;
        if ((*(int *)(lVar6 + 0x18) == 4) &&
           ((iVar3 = (int)(param_1 >> 0x20), iVar3 == -1 || (iVar3 == 1)))) {
          param_1 = param_1 & *(ulonglong *)(lVar6 + 0x10);
        }
      }
      lVar6 = netnode_qsupstr(param_1,0,
                              *(undefined8 *)(&UNK_101992aa0 + (ulonglong)(param_2 & 0xf) * 8),0x53)
      ;
      if (0 < lVar6) {
        return 1;
      }
    }
  }
  return 0;
}

