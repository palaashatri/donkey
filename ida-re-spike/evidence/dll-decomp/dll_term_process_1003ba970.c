// requested: term_process
// resolved: term_process @ 1003ba970


ulonglong term_process(undefined8 param_1)

{
  int iVar1;
  ulonglong uVar2;
  ulonglong uVar3;
  
                    /* 0x3ba970  1771  term_process */
  iVar1 = TerminateProcess(param_1,0xff);
  if (iVar1 == 0) {
    uVar2 = GetLastError();
    uVar3 = uVar2 & 0xffffffff;
    if ((int)uVar2 == 6) {
      return uVar2;
    }
  }
  else {
    uVar3 = 0;
  }
  CloseHandle(param_1);
  return uVar3;
}

