// requested: plugin_name_from_path_or_name
// resolved: plugin_name_from_path_or_name @ 1003c6c10


void plugin_name_from_path_or_name(longlong *param_1,undefined8 param_2)

{
  longlong lVar1;
  longlong lVar2;
  longlong lVar3;
  longlong lVar4;
  longlong lStack_38;
  longlong lStack_30;
  longlong lStack_28;
  
                    /* 0x3c6c10  1297  plugin_name_from_path_or_name */
  lVar2 = func_0x0001003b49f0(param_2);
  lVar3 = get_file_ext(lVar2);
  if (lVar3 == 0) {
    if ((lVar2 == 0) || (lVar3 = func_0x0001015f0e20(lVar2), lVar3 == 0)) {
      param_1[1] = 0;
    }
    else {
      FUN_10002b4d0(param_1,lVar2,lVar3);
    }
  }
  else {
    lVar3 = lVar3 - lVar2;
    lVar1 = lVar3 + -1;
    lStack_38 = 0;
    lStack_30 = 0;
    lStack_28 = 0;
    lVar4 = 0;
    if (lVar1 != 0) {
      if (lVar3 != 0) {
        lStack_38 = qvector_reserve(&lStack_38,0,lVar3,1);
      }
      lStack_30 = lVar3;
      func_0x0001015f0dc6(lStack_38,lVar2,lVar1);
      *(undefined1 *)(lStack_38 + lVar1) = 0;
      lVar4 = lStack_28;
    }
    lVar3 = lStack_30;
    lVar2 = lStack_38;
    lStack_38 = 0;
    lStack_30 = 0;
    lStack_28 = 0;
    if (*param_1 != 0) {
      param_1[1] = 0;
      func_0x0001003afc60(*param_1);
      param_1[2] = 0;
    }
    *param_1 = lVar2;
    param_1[1] = lVar3;
    param_1[2] = lVar4;
    if (lStack_38 != 0) {
      lStack_30 = 0;
      func_0x0001003afc60();
    }
  }
  return;
}

