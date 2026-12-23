// requested: close_linput
// resolved: close_linput @ 1003bef60


void close_linput(int *param_1)

{
  longlong *plVar1;
  
                    /* 0x3bef60  184  close_linput */
  if (param_1 != (int *)0x0) {
    plVar1 = *(longlong **)(param_1 + 2);
    if (*param_1 < 2) {
      qfclose();
    }
    else {
      if (plVar1 != (longlong *)0x0) {
        (**(code **)(*plVar1 + 8))(plVar1,1);
      }
      func_0x0001003afc60(*(undefined8 *)(param_1 + 10));
      func_0x0001003afc60(*(undefined8 *)(param_1 + 8));
    }
    func_0x0001015ef9d4(param_1,0x38);
  }
  return;
}

