// requested: qwrite
// resolved: qwrite @ 1003b7810


int qwrite(undefined8 param_1,undefined8 param_2,longlong param_3)

{
  int iVar1;
  
                    /* 0x3b7810  1471  qwrite */
  iVar1 = _write();
  if (iVar1 != param_3) {
    func_0x0001003b4090((iVar1 != -1) + '\x01');
  }
  return iVar1;
}

