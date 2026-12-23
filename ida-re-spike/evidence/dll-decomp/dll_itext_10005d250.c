// requested: itext
// resolved: itext @ 10005d250


longlong itext(uint param_1)

{
  uint uVar1;
  code *pcVar2;
  longlong lVar3;
  
  if ((int)param_1 < 0) {
    if (under_debugger == '\0') {
      interr(0x21c);
      pcVar2 = (code *)swi(3);
      lVar3 = (*pcVar2)();
      return lVar3;
    }
    pcVar2 = (code *)swi(3);
    lVar3 = (*pcVar2)();
    return lVar3;
  }
  if (lRam0000000101fe5a68 != 0) {
    if (param_1 < *puRam0000000101fe5a60) {
      uVar1 = *(uint *)(*(longlong *)(puRam0000000101fe5a60 + 2) + (longlong)(int)param_1 * 4);
      if (uVar1 != 0) {
        return lRam0000000101fe5a78 + 2 + (ulonglong)uVar1;
      }
    }
  }
  if ((cRam0000000101f6c590 == '\0') || (lRam0000000101fe5a78 == 0)) {
    return 0;
  }
  if (under_debugger == '\0') {
    interr(0x21f);
    pcVar2 = (code *)swi(3);
    lVar3 = (*pcVar2)();
    return lVar3;
  }
  pcVar2 = (code *)swi(3);
  lVar3 = (*pcVar2)();
  return lVar3;
}

