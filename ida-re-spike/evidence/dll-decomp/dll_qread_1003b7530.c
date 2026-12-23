// requested: qread
// resolved: qread @ 1003b7530


ulonglong qread(undefined8 param_1,undefined8 param_2,longlong param_3)

{
  code *pcVar1;
  uint uVar2;
  ulonglong uVar3;
  undefined8 uVar4;
  
                    /* 0x3b7530  1408  qread */
  if (-1 < param_3) {
    uVar2 = _read();
    if ((int)uVar2 != param_3) {
      uVar4 = 1;
      if (uVar2 != 0xffffffff) {
        uVar4 = 3;
      }
      func_0x0001003b4090(uVar4);
    }
    return (ulonglong)uVar2;
  }
  if (under_debugger == '\0') {
    interr(0x4c9);
    pcVar1 = (code *)swi(3);
    uVar3 = (*pcVar1)();
    return uVar3;
  }
  pcVar1 = (code *)swi(3);
  uVar3 = (*pcVar1)();
  return uVar3;
}

