// requested: dirtree_getcwd
// resolved: dirtree_getcwd @ 10033be80


void dirtree_getcwd(undefined8 param_1,longlong param_2)

{
  longlong alStack_28 [4];
  
                    /* 0x33be80  354  dirtree_getcwd */
  FUN_100336f30(param_2,alStack_28,*(undefined8 *)(param_2 + 0x60),0);
  FUN_10004c400(param_1,alStack_28);
  if (alStack_28[0] != 0) {
    alStack_28[1] = 0;
    func_0x0001003afc60();
  }
  return;
}

