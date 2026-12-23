// requested: func_item_iterator_prev
// resolved: func_item_iterator_prev @ 100223880


undefined8 func_item_iterator_prev(undefined8 *param_1,code *param_2,undefined8 param_3)

{
  undefined4 uVar1;
  undefined8 uVar2;
  char cVar3;
  int iVar4;
  longlong lVar5;
  undefined8 *puVar6;
  undefined8 uVar7;
  
                    /* 0x223880  505  func_item_iterator_prev */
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
      iVar4 = *(int *)(param_1 + 1);
      if ((-1 < iVar4) && (iVar4 < *(int *)(puVar6 + 0x10))) {
        puVar6 = (undefined8 *)((longlong)iVar4 * 0x10 + puVar6[0x11]);
      }
    }
    lVar5 = FUN_100075390(uVar2,lVar5,*puVar6,param_2,param_3);
    if (lVar5 != -1) break;
    if (*(int *)(param_1 + 1) < 0) {
      *(undefined4 *)(param_1 + 1) = uVar1;
      return 0;
    }
    iVar4 = *(int *)(param_1 + 1) + -1;
    *(int *)(param_1 + 1) = iVar4;
    puVar6 = (undefined8 *)*param_1;
    if (puVar6 == (undefined8 *)0x0) {
      puVar6 = param_1 + 2;
    }
    else if ((-1 < iVar4) && (iVar4 < *(int *)(puVar6 + 0x10))) {
      puVar6 = (undefined8 *)((longlong)iVar4 * 0x10 + puVar6[0x11]);
    }
    lVar5 = puVar6[1] + -1;
    if (param_2 == (code *)0x0) break;
    uVar7 = FUN_10006d8f0(uVar2,lVar5,1);
    cVar3 = (*param_2)(uVar7,param_3);
  } while (cVar3 == '\0');
  param_1[4] = lVar5;
  return 1;
}

