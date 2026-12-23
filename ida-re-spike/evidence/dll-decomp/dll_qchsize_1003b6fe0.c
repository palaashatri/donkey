// requested: qchsize
// resolved: qchsize @ 1003b6fe0


ulonglong qchsize(undefined4 param_1,ulonglong param_2)

{
  int iVar1;
  ulonglong uVar2;
  longlong lVar3;
  undefined1 auStackX_10 [8];
  
                    /* 0x3b6fe0  1341  qchsize */
  uVar2 = qfilelength();
  if (uVar2 < param_2) {
    auStackX_10[0] = 0;
    lVar3 = _lseeki64(param_1,param_2 - 1,0);
    if (lVar3 == -1) {
      func_0x0001003b4090(1);
    }
    if (lVar3 != param_2 - 1) goto code_r0x0001003b706f;
    iVar1 = _write(param_1,auStackX_10,1);
    if (iVar1 != 1) {
      func_0x0001003b4090((iVar1 != -1) + '\x01');
    }
    uVar2 = (ulonglong)-(uint)(iVar1 != 1);
  }
  else {
    uVar2 = _chsize_s(param_1,param_2);
  }
  if ((int)uVar2 == 0) {
    return uVar2;
  }
code_r0x0001003b706f:
  func_0x0001003b4090(1);
  return 0xffffffff;
}

