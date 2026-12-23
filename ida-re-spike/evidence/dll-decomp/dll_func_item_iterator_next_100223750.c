// requested: func_item_iterator_next
// resolved: func_item_iterator_next @ 100223750


undefined8 func_item_iterator_next(longlong *param_1,code *param_2,undefined8 param_3)

{
  undefined8 uVar1;
  longlong lVar2;
  char cVar3;
  int iVar4;
  longlong lVar5;
  longlong *plVar6;
  undefined8 uVar7;
  
                    /* 0x223750  504  func_item_iterator_next */
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  FUN_10021f660(uVar1,*param_1,1);
  lVar2 = param_1[1];
  lVar5 = param_1[4];
  do {
    plVar6 = (longlong *)*param_1;
    if (plVar6 == (longlong *)0x0) {
      plVar6 = param_1 + 2;
    }
    else {
      iVar4 = (int)param_1[1];
      if ((-1 < iVar4) && (iVar4 < (int)plVar6[0x10])) {
        plVar6 = (longlong *)((longlong)iVar4 * 0x10 + plVar6[0x11]);
      }
    }
    lVar5 = FUN_100073da0(uVar1,lVar5,plVar6[1],param_2,param_3);
    if (lVar5 != -1) break;
    plVar6 = (longlong *)*param_1;
    if ((plVar6 == (longlong *)0x0) ||
       (iVar4 = (int)param_1[1] + 1, *(int *)(plVar6 + 0x10) <= iVar4)) {
      *(int *)(param_1 + 1) = (int)lVar2;
      return 0;
    }
    *(int *)(param_1 + 1) = iVar4;
    if ((-1 < iVar4) && (iVar4 < *(int *)(plVar6 + 0x10))) {
      plVar6 = (longlong *)((longlong)iVar4 * 0x10 + plVar6[0x11]);
    }
    lVar5 = *plVar6;
    if (param_2 == (code *)0x0) break;
    uVar7 = FUN_10006d8f0(uVar1,lVar5,1);
    cVar3 = (*param_2)(uVar7,param_3);
  } while (cVar3 == '\0');
  param_1[4] = lVar5;
  return 1;
}

