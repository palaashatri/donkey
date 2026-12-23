// requested: get_undo_param
// resolved: get_undo_param @ 10010ec50


ulonglong get_undo_param(int param_1)

{
  longlong lVar1;
  code *pcVar2;
  ulonglong uVar3;
  
                    /* 0x10ec50  831  get_undo_param */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x718);
  if (param_1 == 0) {
    if ((*(longlong *)(lVar1 + 0x58) == 0) || (*(longlong *)(lVar1 + 0x60) == 0)) {
      return 0;
    }
    return 1;
  }
  if (param_1 == 1) {
    return *(ulonglong *)(lVar1 + 0x60);
  }
  if (param_1 == 2) {
    return *(ulonglong *)(lVar1 + 0x58);
  }
  if (param_1 == 3) {
    return (ulonglong)*(byte *)(lVar1 + 0x70);
  }
  if (under_debugger == '\0') {
    interr(0x6da);
    pcVar2 = (code *)swi(3);
    uVar3 = (*pcVar2)();
    return uVar3;
  }
  pcVar2 = (code *)swi(3);
  uVar3 = (*pcVar2)();
  return uVar3;
}

