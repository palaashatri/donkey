// requested: get_reg_name
// resolved: get_reg_name @ 10022a030


longlong get_reg_name(undefined8 *param_1,int param_2,undefined8 param_3,int param_4)

{
  longlong lVar1;
  longlong lVar2;
  longlong lVar3;
  undefined8 uVar4;
  
                    /* 0x22a030  763  get_reg_name */
  lVar3 = 0;
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  if (param_1 != (undefined8 *)0x0) {
    param_1[1] = 0;
  }
  lVar2 = FUN_10004bce0(0x33,param_1,param_2,param_3,param_4);
  if (lVar2 == 0) {
    if (param_4 != -1) {
      lVar3 = FUN_100229e00(lVar1,param_1,param_4);
      if (lVar3 < 0) {
        return lVar3;
      }
      if (param_1 != (undefined8 *)0x0) {
        FUN_10002e830(param_1,0x3a);
      }
      lVar3 = lVar3 + 1;
    }
    if ((param_2 < 0) || (lVar1 = *(longlong *)(lVar1 + 0x10), *(int *)(lVar1 + 0x40) <= param_2)) {
      lVar2 = -1;
    }
    else {
      lVar1 = *(longlong *)(*(longlong *)(lVar1 + 0x38) + (longlong)param_2 * 8);
      if (param_1 != (undefined8 *)0x0) {
        if ((ulonglong)param_1[2] < 0x10) {
          uVar4 = qvector_reserve(param_1,*param_1,0x10,1);
          *param_1 = uVar4;
        }
        if (lVar1 != 0) {
          uVar4 = func_0x0001015f0e20(lVar1);
          FUN_10002b430(param_1,lVar1,uVar4);
        }
      }
      lVar2 = func_0x0001015f0e20(lVar1);
      if (-1 < lVar2) {
        lVar2 = lVar2 + lVar3;
      }
    }
  }
  return lVar2;
}

