// requested: invoke_callbacks
// resolved: invoke_callbacks @ 1000e5220


longlong invoke_callbacks(uint param_1,int param_2,undefined8 *param_3)

{
  code *pcVar1;
  char cVar2;
  int iVar3;
  longlong lVar4;
  
                    /* 0xe5220  973  invoke_callbacks */
  cVar2 = func_0x00010009ef90();
  if (cVar2 == '\0') {
    lVar4 = 0;
  }
  else {
    lVar4 = *(longlong *)(lRam0000000101fddb40 + 0x690);
  }
  if (8 < param_1) {
    if (under_debugger == '\0') {
      interr(0x57b);
      pcVar1 = (code *)swi(3);
      lVar4 = (*pcVar1)();
      return lVar4;
    }
    pcVar1 = (code *)swi(3);
    lVar4 = (*pcVar1)();
    return lVar4;
  }
  if (lVar4 == 0) {
    if (lRam0000000101fddb78 != 0) {
      qmutex_lock();
    }
    lVar4 = FUN_1000e43e0(0x101fddb80,param_1,param_2,param_3);
    if (lRam0000000101fddb78 != 0) {
      qmutex_unlock();
    }
  }
  else {
    lVar4 = FUN_1000e43e0(lVar4 + 8,param_1,param_2,param_3);
  }
  if (((lVar4 == 0) && (param_1 == 0)) && (param_2 == 0x4b)) {
    iVar3 = ieee_realcvt(*param_3,param_3[1],*(undefined2 *)(param_3 + 2));
    lVar4 = (longlong)iVar3;
  }
  return lVar4;
}

