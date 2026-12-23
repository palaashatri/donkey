// requested: qdup
// resolved: qdup @ 1003b7140


ulonglong qdup(void)

{
  ulonglong uVar1;
  
                    /* 0x3b7140  1351  qdup */
  uVar1 = _dup();
  if ((int)uVar1 == -1) {
    func_0x0001003b4090(1);
    uVar1 = uVar1 & 0xffffffff;
  }
  return uVar1;
}

