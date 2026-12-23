// requested: qexit
// resolved: qexit @ 1003af640


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void qexit(undefined4 param_1)

{
  code *pcVar1;
  char cVar2;
  longlong *plVar3;
  
                    /* 0x3af640  1353  qexit */
  uRam0000000101fe60f8 = 1;
  if (lRam0000000101fe60f0 == 0) goto code_r0x0001003af73d;
  if (lRam0000000101fe60e8 != 0) {
    plVar3 = (longlong *)FUN_1015ef998(0x20);
    if (plVar3 == (longlong *)0x0) {
      plVar3 = (longlong *)0x0;
    }
    else {
      plVar3[1] = 0;
      plVar3[2] = 0;
      *plVar3 = (longlong)&UNK_1019c6aa0;
      *(undefined4 *)(plVar3 + 3) = param_1;
      *(undefined1 *)((longlong)plVar3 + 0x1c) = 1;
    }
    cVar2 = is_main_thread();
    if (cVar2 == '\0') {
      (*_callui)(0x56,plVar3,2);
      if (plVar3 == (longlong *)0x0) goto DAT_1003af718;
    }
    else if (*(code **)*plVar3 == FUN_1003aeec0) {
      FUN_1003aeec0();
    }
    else {
      (**(code **)*plVar3)(plVar3);
    }
    if (*(code **)(*plVar3 + 8) == FUN_1003aeb40) {
      FUN_1003aeb40();
    }
    else {
      (**(code **)(*plVar3 + 8))(plVar3,1);
    }
  }
DAT_1003af718:
  if (cRam0000000101fe6108 == '\0') {
    cRam0000000101fe6108 = 1;
    if (under_debugger == '\0') {
      interr(0x222);
      pcVar1 = (code *)swi(3);
      (*pcVar1)();
      return;
    }
    pcVar1 = (code *)swi(3);
    (*pcVar1)();
    return;
  }
code_r0x0001003af73d:
  exit(param_1);
  pcVar1 = (code *)swi(3);
  (*pcVar1)();
  return;
}

