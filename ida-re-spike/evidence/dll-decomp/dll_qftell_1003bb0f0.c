// requested: qftell
// resolved: qftell @ 1003bb0f0


longlong qftell(longlong param_1)

{
  undefined4 *puVar1;
  longlong lVar2;
  
                    /* 0x3bb0f0  1373  qftell */
  if (param_1 == 0) {
    func_0x0001003b4090(1);
    puVar1 = (undefined4 *)_errno();
    *puVar1 = 9;
    func_0x0001003b4090(1);
    return -1;
  }
  lVar2 = _ftelli64();
  if (lVar2 == -1) {
    func_0x0001003b4090(1);
  }
  return lVar2;
}

