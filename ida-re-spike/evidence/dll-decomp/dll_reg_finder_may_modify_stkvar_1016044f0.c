// requested: reg_finder_may_modify_stkvar
// resolved: reg_finder_may_modify_stkvar @ 1016044f0


ulonglong reg_finder_may_modify_stkvar
                    (longlong param_1,undefined8 param_2,ulonglong param_3,longlong param_4)

{
  ushort uVar1;
  longlong lVar2;
  char cVar3;
  int iVar4;
  ulonglong uVar5;
  uint uVar6;
  uint uVar7;
  
                    /* 0x16044f0  1527  reg_finder_may_modify_stkvar */
  uVar5 = param_3 >> 0x1f & 1;
  if ((char)uVar5 == '\0') {
    return uVar5;
  }
  if (((*(byte *)(param_1 + 0x14) & 1) != 0) && (cVar3 = is_call_insn(param_4), cVar3 != '\0')) {
    FUN_101602b30(param_2,param_4);
    return 1;
  }
  uVar5 = 0;
  lVar2 = *(longlong *)(*(longlong *)(param_1 + 8) + 0x10);
  uVar1 = *(ushort *)(param_4 + 0x18);
  if (((int)(uint)uVar1 < *(int *)(lVar2 + 0x68)) || (*(int *)(lVar2 + 0x6c) <= (int)(uint)uVar1)) {
    uVar6 = 0;
  }
  else {
    uVar6 = *(uint *)(*(longlong *)(lVar2 + 0x70) + 8 +
                     (longlong)(int)((uint)uVar1 - *(int *)(lVar2 + 0x68)) * 0x10);
  }
  if (0 < *(int *)(param_1 + 0x10)) {
    do {
      uVar7 = (uint)uVar5;
      if (((uVar7 < 8) && ((*(uint *)(&UNK_101995a38 + uVar5 * 4) & uVar6) != 0)) &&
         (iVar4 = FUN_1015fd700(param_1,param_3 & 0xffffffff,
                                param_4 + ((longlong)(int)uVar7 + 1) * 0x28,param_4), iVar4 != 2)) {
        uVar5 = FUN_101602a90(param_1,param_2,param_4);
        return uVar5;
      }
      uVar5 = (ulonglong)(uVar7 + 1);
    } while ((int)(uVar7 + 1) < *(int *)(param_1 + 0x10));
  }
  return 0;
}

