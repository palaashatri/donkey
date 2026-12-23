// requested: eval_expr_long
// resolved: eval_expr_long @ 10034c520


undefined8 eval_expr_long(longlong *param_1,undefined8 param_2,undefined8 param_3,longlong param_4)

{
  char cVar1;
  undefined8 uVar2;
  longlong lVar3;
  undefined *puStack_50;
  undefined8 uStack_48;
  undefined1 auStack_40 [8];
  longlong lStack_38;
  undefined8 uStack_30;
  undefined8 uStack_28;
  
                    /* 0x34c520  413  eval_expr_long */
  uVar2 = uRam0000000101fe5ad0;
  auStack_40[0] = 2;
  uStack_30 = 0;
  uStack_28 = 0;
  lStack_38 = 0;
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
  qmutex_unlock(uVar2);
  if (lVar3 == 0) {
    FUN_10002b4d0(param_4,&UNK_1019bfe28,0x15);
    free_idcv(auStack_40);
    auStack_40[0] = 2;
    puStack_50 = &UNK_1019bfc68;
    uStack_48 = param_2;
    lStack_38 = lVar3;
    cVar1 = eval_idc_snippet(auStack_40,param_3,param_4,&puStack_50);
  }
  else {
    if (*(code **)(lVar3 + 0x40) == (code *)0x0) {
      if (param_4 != 0) {
        FUN_10002cc20(param_4,&UNK_1019bfe40,*(undefined8 *)(lVar3 + 0x10));
      }
      *(int *)(lVar3 + 0xc) = *(int *)(lVar3 + 0xc) + -1;
      uVar2 = 0;
      goto code_r0x00010034c651;
    }
    cVar1 = (**(code **)(lVar3 + 0x40))(auStack_40,param_2,param_3,param_4,lVar3);
    *(int *)(lVar3 + 0xc) = *(int *)(lVar3 + 0xc) + -1;
  }
  if (cVar1 == '\0') {
    uVar2 = 0;
  }
  else {
    idcv_long(auStack_40);
    *param_1 = lStack_38;
    uVar2 = 1;
  }
code_r0x00010034c651:
  free_idcv(auStack_40);
  return uVar2;
}

