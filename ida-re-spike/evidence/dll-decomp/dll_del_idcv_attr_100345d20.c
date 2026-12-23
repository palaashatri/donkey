// requested: del_idcv_attr
// resolved: del_idcv_attr @ 100345d20


ulonglong del_idcv_attr(char *param_1,longlong param_2)

{
  uint uVar1;
  longlong lVar2;
  longlong lVar3;
  longlong lVar4;
  ulonglong uVar5;
  longlong lStack_28;
  longlong lStack_20;
  undefined8 uStack_18;
  
                    /* 0x345d20  288  del_idcv_attr */
  if ((param_1 == (char *)0x0) || (*param_1 != '\x05')) {
    uVar5 = func_0x0001003b4090(0x5fc);
  }
  else {
    lStack_28 = 0;
    lStack_20 = 0;
    uStack_18 = 0;
    if (param_2 != 0) {
      lVar2 = func_0x0001015f0e20(param_2);
      lVar4 = lVar2 + 1;
      lVar3 = 0;
      if (lVar4 != 0) {
        lVar3 = qvector_reserve(&lStack_28,0,lVar4,1);
        lStack_28 = lVar3;
      }
      lStack_20 = lVar4;
      func_0x0001015f0dc6(lVar3,param_2,lVar2);
      *(undefined1 *)(lVar2 + lStack_28) = 0;
    }
    lVar4 = FUN_100340e30(*(undefined8 *)(param_1 + 8),&lStack_28);
    if (lVar4 == 0) {
      set_error_string(0,param_2);
      uVar1 = func_0x0001003b4090(0x602);
      uVar5 = (ulonglong)uVar1;
    }
    else {
      uVar5 = 0;
    }
    if (lStack_28 != 0) {
      lStack_20 = 0;
      func_0x0001003afc60();
    }
  }
  return uVar5;
}

