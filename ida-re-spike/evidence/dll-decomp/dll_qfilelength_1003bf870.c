// requested: qfilelength
// resolved: qfilelength @ 1003bf870


undefined8 qfilelength(undefined4 param_1)

{
  longlong lVar1;
  undefined8 uVar2;
  
                    /* 0x3bf870  1358  qfilelength */
  lVar1 = qtell();
  if (lVar1 == -1) {
    return 0xffffffffffffffff;
  }
  uVar2 = qseek(param_1,0,2);
  qseek(param_1,lVar1,0);
  return uVar2;
}

