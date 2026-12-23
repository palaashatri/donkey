// requested: qfclose
// resolved: qfclose @ 1003baf60


int qfclose(longlong param_1)

{
  int iVar1;
  undefined4 *puVar2;
  
                    /* 0x3baf60  1354  qfclose */
  if (param_1 == 0) {
    func_0x0001003b4090(1);
    puVar2 = (undefined4 *)_errno();
    *puVar2 = 9;
    func_0x0001003b4090(1);
    return -1;
  }
  iVar1 = fclose();
  if (iVar1 != 0) {
    func_0x0001003b4090(1);
  }
  return iVar1;
}

