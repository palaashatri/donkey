// requested: eval_expr
// resolved: eval_expr @ 10034c400


ulonglong eval_expr(undefined1 *param_1,undefined8 param_2,undefined8 param_3,longlong param_4)

{
  undefined8 uVar1;
  ulonglong uVar2;
  longlong lVar3;
  undefined *puStack_30;
  undefined8 uStack_28;
  
                    /* 0x34c400  412  eval_expr */
  uVar1 = uRam0000000101fe5ad0;
  qmutex_lock(uRam0000000101fe5ad0);
  if (uRam0000000101fe5af0 < uRam0000000101fe5ae0) {
    lVar3 = *(longlong *)(lRam0000000101fe5ad8 + uRam0000000101fe5af0 * 8);
    if (lVar3 != 0) {
      *(int *)(lVar3 + 0xc) = *(int *)(lVar3 + 0xc) + 1;
    }
  }
  else {
    lVar3 = 0;
  }
  qmutex_unlock(uVar1);
  if (lVar3 == 0) {
    FUN_10002b4d0(param_4,&UNK_1019bfe28,0x15);
    if (param_1 != (undefined1 *)0x0) {
      free_idcv(param_1);
      *param_1 = 2;
      *(undefined8 *)(param_1 + 8) = 0;
    }
    puStack_30 = &UNK_1019bfc68;
    uStack_28 = param_2;
    uVar2 = eval_idc_snippet(param_1,param_3,param_4,&puStack_30);
  }
  else if (*(code **)(lVar3 + 0x40) == (code *)0x0) {
    uVar2 = 0;
    if (param_4 != 0) {
      uVar2 = FUN_10002cc20(param_4,&UNK_1019bfe40,*(undefined8 *)(lVar3 + 0x10));
    }
    uVar2 = uVar2 & 0xffffffffffffff00;
  }
  else {
    uVar2 = (**(code **)(lVar3 + 0x40))(param_1,param_2,param_3,param_4,lVar3);
  }
  if (lVar3 != 0) {
    *(int *)(lVar3 + 0xc) = *(int *)(lVar3 + 0xc) + -1;
  }
  return uVar2;
}

