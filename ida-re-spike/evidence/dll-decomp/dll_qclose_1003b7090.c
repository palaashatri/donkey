// requested: qclose
// resolved: qclose @ 1003b7090


ulonglong qclose(void)

{
  ulonglong uVar1;
  
                    /* 0x3b7090  1343  qclose */
  uVar1 = _close();
  if ((int)uVar1 == -1) {
    func_0x0001003b4090(1);
    uVar1 = uVar1 & 0xffffffff;
  }
  return uVar1;
}

