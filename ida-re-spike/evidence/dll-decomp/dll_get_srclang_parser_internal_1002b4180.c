// requested: get_srclang_parser_internal
// resolved: get_srclang_parser_internal @ 1002b4180


longlong get_srclang_parser_internal(void)

{
  undefined8 uVar1;
  code *pcVar2;
  longlong lVar3;
  
                    /* 0x2b4180  790  get_srclang_parser_internal */
  lVar3 = *(longlong *)(lRam0000000101fddb40 + 0x740);
  uVar1 = *(undefined8 *)(lVar3 + 8);
  qmutex_lock(uVar1);
  if (*(ulonglong *)(lVar3 + 0x20) <= *(ulonglong *)(lVar3 + 0x10)) {
    if (under_debugger == '\0') {
      interr(0x827);
      pcVar2 = (code *)swi(3);
      lVar3 = (*pcVar2)();
      return lVar3;
    }
    pcVar2 = (code *)swi(3);
    lVar3 = (*pcVar2)();
    return lVar3;
  }
  lVar3 = *(longlong *)(*(longlong *)(lVar3 + 0x18) + *(ulonglong *)(lVar3 + 0x10) * 8);
  if (lVar3 != 0) {
    *(int *)(lVar3 + 0xc) = *(int *)(lVar3 + 0xc) + 1;
    qmutex_unlock(uVar1);
    return lVar3;
  }
  if (under_debugger == '\0') {
    interr(0x828);
    pcVar2 = (code *)swi(3);
    lVar3 = (*pcVar2)();
    return lVar3;
  }
  pcVar2 = (code *)swi(3);
  lVar3 = (*pcVar2)();
  return lVar3;
}

