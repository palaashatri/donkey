// requested: qfseek
// resolved: qfseek @ 1003bb090


int qfseek(longlong param_1)

{
  int iVar1;
  undefined4 *puVar2;
  
                    /* 0x3bb090  1369  qfseek */
  if (param_1 == 0) {
    func_0x0001003b4090(1);
    puVar2 = (undefined4 *)_errno();
    *puVar2 = 9;
    func_0x0001003b4090(1);
    return -1;
  }
  iVar1 = _fseeki64();
  if (iVar1 != 0) {
    func_0x0001003b4090(1);
  }
  return iVar1;
}

