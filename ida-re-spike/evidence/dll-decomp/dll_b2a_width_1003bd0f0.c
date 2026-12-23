// requested: b2a_width
// resolved: b2a_width @ 1003bd0f0


undefined8 b2a_width(int param_1,int param_2)

{
  ulonglong uVar1;
  int iVar2;
  bool bVar3;
  
                    /* 0x3bd0f0  82  b2a_width */
  iVar2 = 0;
  if (param_1 < 0x11) {
    iVar2 = param_1;
  }
  if (iVar2 == 0) {
    iVar2 = 8;
  }
  else if (iVar2 < 0x11) {
    if (iVar2 < 1) {
      return 2;
    }
  }
  else {
    iVar2 = 0x10;
  }
  if (param_2 == 0) {
    param_2 = get_default_radix();
  }
  if (param_2 == 2) {
    uVar1 = 3;
  }
  else if (param_2 == 8) {
    uVar1 = 2;
  }
  else {
    bVar3 = param_2 == 10;
    if (!bVar3) {
      if (param_2 != 0x10) {
        param_2 = 0x10;
      }
      bVar3 = param_2 == 10;
    }
    uVar1 = (ulonglong)bVar3;
  }
  return *(undefined8 *)(&UNK_1019c83a8 + (uVar1 * 0x10 + (longlong)iVar2) * 8);
}

