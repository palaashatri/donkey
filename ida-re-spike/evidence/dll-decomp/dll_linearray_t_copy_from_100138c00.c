// requested: linearray_t_copy_from
// resolved: linearray_t_copy_from @ 100138c00


void linearray_t_copy_from(longlong *param_1,longlong *param_2)

{
  longlong lVar1;
  longlong lVar2;
  longlong lVar3;
  longlong *plVar4;
  longlong lVar5;
  longlong lVar6;
  undefined8 *puVar7;
  
  func_0x0001003afc60(param_1[3]);
  param_1[3] = 0;
  if ((longlong *)param_2[3] != (longlong *)0x0) {
    lVar2 = (**(code **)(*(longlong *)param_2[3] + 0x10))();
    param_1[3] = lVar2;
  }
  param_1[4] = param_2[4];
  lVar6 = 0;
  lVar2 = param_2[1];
  lVar5 = 0;
  if (lVar2 != 0) {
    lVar6 = qalloc_or_throw(lVar2 * 0x18);
    plVar4 = (longlong *)(lVar6 + 8);
    lVar5 = lVar2;
    do {
      puVar7 = (undefined8 *)((longlong)plVar4 + *param_2 + (-8 - lVar6));
      plVar4[-1] = 0;
      *plVar4 = 0;
      plVar4[1] = 0;
      lVar1 = puVar7[1];
      if (lVar1 != 0) {
        lVar3 = qalloc_or_throw(lVar1);
        plVar4[-1] = lVar3;
        plVar4[1] = lVar1;
        func_0x0001015f0de4(lVar3,*puVar7,lVar1);
        *plVar4 = lVar1;
      }
      plVar4 = plVar4 + 3;
      lVar5 = lVar5 + -1;
    } while (lVar5 != 0);
    lVar5 = lVar2;
  }
  if (*param_1 != 0) {
    FUN_100036860(param_1,0);
    func_0x0001003afc60(*param_1);
    param_1[2] = 0;
  }
  *param_1 = lVar6;
  param_1[1] = lVar5;
  param_1[2] = lVar5;
  *(char *)(param_1 + 5) = (char)param_2[5];
  *(undefined4 *)((longlong)param_1 + 0x2c) = *(undefined4 *)((longlong)param_2 + 0x2c);
  if (param_1 + 6 != param_2 + 6) {
    lVar2 = param_2[7] + -1;
    if (param_2[7] == 0) {
      lVar2 = 0;
    }
    if (lVar2 == 0) {
      param_1[7] = 0;
    }
    else {
      FUN_10002b4d0(param_1 + 6,param_2[6]);
    }
  }
  *(int *)(param_1 + 9) = (int)param_2[9];
  return;
}

