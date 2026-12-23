// requested: free_loaders_list
// resolved: free_loaders_list @ 10025d9c0


void free_loaders_list(longlong *param_1)

{
  longlong *plVar1;
  
                    /* 0x25d9c0  495  free_loaders_list */
  if (param_1 != (longlong *)0x0) {
    do {
      plVar1 = (longlong *)*param_1;
      if (param_1[7] != 0) {
        param_1[8] = 0;
        func_0x0001003afc60();
        param_1[7] = 0;
        param_1[9] = 0;
      }
      if (param_1[4] != 0) {
        param_1[5] = 0;
        func_0x0001003afc60();
        param_1[4] = 0;
        param_1[6] = 0;
      }
      if (param_1[1] != 0) {
        param_1[2] = 0;
        func_0x0001003afc60();
        param_1[1] = 0;
        param_1[3] = 0;
      }
      func_0x0001015ef9d4(param_1,0x60);
      param_1 = plVar1;
    } while (plVar1 != (longlong *)0x0);
  }
  return;
}

