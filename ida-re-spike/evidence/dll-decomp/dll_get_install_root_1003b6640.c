// requested: get_install_root
// resolved: get_install_root @ 1003b6640


void get_install_root(longlong *param_1)

{
  longlong lVar1;
  longlong lVar2;
  longlong lVar3;
  longlong lVar4;
  longlong lStack_28;
  longlong lStack_20;
  longlong lStack_18;
  
                    /* 0x3b6640  667  get_install_root */
  lVar1 = idadir(0);
  lStack_28 = 0;
  lStack_20 = 0;
  lStack_18 = 0;
  lVar4 = 0;
  if (lVar1 != 0) {
    lVar2 = func_0x0001015f0e20(lVar1);
    lVar4 = lVar2 + 1;
    lVar3 = 0;
    if (lVar4 != 0) {
      lVar3 = qvector_reserve(&lStack_28,0,lVar4,1);
      lStack_28 = lVar3;
    }
    lStack_20 = lVar4;
    func_0x0001015f0dc6(lVar3,lVar1,lVar2);
    *(undefined1 *)(lVar2 + lStack_28) = 0;
    lVar4 = lStack_18;
  }
  lVar1 = *param_1;
  lStack_18 = param_1[2];
  *param_1 = lStack_28;
  param_1[1] = lStack_20;
  param_1[2] = lVar4;
  if (lVar1 != 0) {
    lStack_20 = 0;
    lStack_28 = lVar1;
    func_0x0001003afc60();
  }
  return;
}

