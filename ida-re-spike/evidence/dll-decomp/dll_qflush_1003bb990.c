// requested: qflush
// resolved: qflush @ 1003bb990


undefined8 qflush(longlong param_1)

{
  int iVar1;
  undefined4 uVar2;
  undefined4 *puVar3;
  undefined8 uVar4;
  
                    /* 0x3bb990  1363  qflush */
  if (param_1 == 0) {
    func_0x0001003b4090(1);
    puVar3 = (undefined4 *)_errno();
    *puVar3 = 9;
    func_0x0001003b4090(1);
    return 1;
  }
  iVar1 = fflush();
  if (iVar1 == 0) {
    uVar2 = _fileno(param_1);
    iVar1 = _dup(uVar2);
    if (iVar1 != -1) {
      uVar4 = _close(iVar1);
      if ((int)uVar4 == 0) {
        return uVar4;
      }
    }
  }
  func_0x0001003b4090(1);
  return 0xffffffff;
}

