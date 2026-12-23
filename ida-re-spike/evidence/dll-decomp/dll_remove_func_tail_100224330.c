// requested: remove_func_tail
// resolved: remove_func_tail @ 100224330


undefined8 remove_func_tail(undefined8 *param_1,undefined8 param_2)

{
  undefined8 uVar1;
  longlong lVar2;
  int iVar3;
  undefined8 *puVar4;
  longlong lVar5;
  undefined8 uVar6;
  ulonglong uVar7;
  undefined8 *puVar8;
  undefined8 uVar9;
  undefined8 uVar10;
  
                    /* 0x224330  1561  remove_func_tail */
  lVar2 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  puVar8 = (undefined8 *)FUN_10021a110(lVar2,param_1,param_2);
  if (puVar8 != (undefined8 *)0x0) {
    uVar1 = *puVar8;
    puVar4 = (undefined8 *)FUN_10013ab00(lVar2 + 0x588,uVar1);
    iVar3 = FUN_10013adc0(lVar2 + 0x588,puVar4);
    if (iVar3 < 1) {
      FUN_10013af10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588,param_1);
      FUN_10006c370(0x28,param_1,puVar8);
      param_1[2] = param_1[2] & 0xfffffffffffffbff;
      *(int *)(param_1 + 0x10) = *(int *)(param_1 + 0x10) + -1;
      func_0x0001015f0dc6(puVar8,puVar8 + 2,
                          ((longlong)*(int *)(param_1 + 0x10) * 0x10 - (longlong)puVar8) +
                          param_1[0x11] & 0xfffffffffffffff0);
      uVar6 = 0;
      if ((ulonglong)((longlong)*(int *)(param_1 + 0x10) << 4) <
          (ulonglong)(longlong)*(int *)(param_1 + 0x10)) {
        uVar10 = 0;
      }
      else {
        uVar10 = qrealloc(param_1[0x11]);
      }
      param_1[0x11] = uVar10;
      FUN_100222ef0(lVar2,param_1,1);
      uVar10 = 0;
      if (puVar4 == (undefined8 *)0x0) {
        FUN_10004bc80(&UNK_1019ad900,uVar1);
        uVar9 = uVar6;
      }
      else {
        uVar9 = *puVar4;
        uVar10 = puVar4[1];
        lVar5 = FUN_10021a210(lVar2,puVar4,*param_1);
        if (lVar5 != 0) {
          *(int *)(puVar4 + 4) = *(int *)(puVar4 + 4) + -1;
          func_0x0001015f0dc6(lVar5,lVar5 + 8,
                              ((longlong)*(int *)(puVar4 + 4) * 8 - lVar5) + puVar4[5] &
                              0xfffffffffffffff8);
          if ((ulonglong)(longlong)*(int *)(puVar4 + 4) <=
              (ulonglong)((longlong)*(int *)(puVar4 + 4) * 8)) {
            uVar6 = qrealloc(puVar4[5]);
          }
          puVar4[5] = uVar6;
          FUN_100222df0(lVar2,puVar4,1);
        }
        uVar7 = get_merge_state();
        FUN_100221f00(lVar2,param_1,puVar4,(uVar7 & 2) == 0);
      }
      if (puVar4 != (undefined8 *)0x0) {
        FUN_1002514d0(lVar2,param_1,uVar9,uVar10);
      }
      uVar7 = get_merge_state();
      if ((uVar7 & 2) == 0) {
        FUN_100218050(lVar2,param_1);
      }
      FUN_10006c370(0x29,param_1,uVar1);
      FUN_10013bc10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588,param_1);
      return 1;
    }
  }
  return 0;
}

