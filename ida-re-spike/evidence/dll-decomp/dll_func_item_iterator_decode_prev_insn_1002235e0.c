// requested: func_item_iterator_decode_prev_insn
// resolved: func_item_iterator_decode_prev_insn @ 1002235e0


undefined8 func_item_iterator_decode_prev_insn(undefined8 *param_1,undefined8 param_2)

{
  undefined4 uVar1;
  undefined8 uVar2;
  int iVar3;
  uint uVar4;
  longlong lVar5;
  undefined8 *puVar6;
  
                    /* 0x2235e0  503  func_item_iterator_decode_prev_insn */
  uVar2 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  FUN_10021f660(uVar2,*param_1,1);
  uVar1 = *(undefined4 *)(param_1 + 1);
  lVar5 = param_1[4];
  do {
    puVar6 = (undefined8 *)*param_1;
    if (puVar6 == (undefined8 *)0x0) {
      puVar6 = param_1 + 2;
    }
    else {
      iVar3 = *(int *)(param_1 + 1);
      if ((-1 < iVar3) && (iVar3 < *(int *)(puVar6 + 0x10))) {
        puVar6 = (undefined8 *)((longlong)iVar3 * 0x10 + puVar6[0x11]);
      }
    }
    lVar5 = FUN_100075390(uVar2,lVar5,*puVar6,&UNK_1002190c0,0);
    if (lVar5 != -1) break;
    if (*(int *)(param_1 + 1) < 0) {
      *(undefined4 *)(param_1 + 1) = uVar1;
      return 0;
    }
    iVar3 = *(int *)(param_1 + 1) + -1;
    *(int *)(param_1 + 1) = iVar3;
    puVar6 = (undefined8 *)*param_1;
    if (puVar6 == (undefined8 *)0x0) {
      puVar6 = param_1 + 2;
    }
    else if ((-1 < iVar3) && (iVar3 < *(int *)(puVar6 + 0x10))) {
      puVar6 = (undefined8 *)((longlong)iVar3 * 0x10 + puVar6[0x11]);
    }
    lVar5 = puVar6[1] + -1;
    uVar4 = FUN_10006d8f0(uVar2,lVar5,1);
  } while ((uVar4 & 0x600) == 0x200);
  param_1[4] = lVar5;
  uVar4 = FUN_10006d8f0(uVar2,lVar5,4);
  if (((uVar4 & 0x600) == 0x600) && (iVar3 = decode_insn(param_2,param_1[4]), iVar3 != 0)) {
    return 1;
  }
  return 0;
}

