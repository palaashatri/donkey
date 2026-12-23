// requested: qfsync
// resolved: qfsync @ 1003b72a0


int qfsync(void)

{
  int iVar1;
  
                    /* 0x3b72a0  1372  qfsync */
  iVar1 = _dup();
  if (iVar1 == -1) {
    func_0x0001003b4090(1);
    return -1;
  }
  iVar1 = _close(iVar1);
  if (iVar1 == -1) {
    func_0x0001003b4090(1);
  }
  return iVar1;
}

