// requested: qtouchfile
// resolved: qtouchfile @ 1003b77e0


ulonglong qtouchfile(undefined8 param_1)

{
  ulonglong uVar1;
  
                    /* 0x3b77e0  1457  qtouchfile */
  uVar1 = _utime64(param_1,0);
  if ((int)uVar1 == -1) {
    func_0x0001003b4090(1);
    uVar1 = uVar1 & 0xffffffff;
  }
  return uVar1;
}

