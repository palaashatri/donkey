// requested: 0x10160c510
// resolved: FUN_10160c510 @ 10160c510


longlong FUN_10160c510(longlong param_1)

{
  code *pcVar1;
  longlong lVar2;
  
  if (*(short *)(param_1 + 0x662) == 1) {
    lVar2 = 0x101fef480;
  }
  else {
    lVar2 = *(longlong *)(param_1 + 0xa68) + -0x20;
    if (*(longlong *)(*(longlong *)(param_1 + 0xa68) + -0x18) == 0) {
      if (under_debugger == '\0') {
        interr(0x352);
        pcVar1 = (code *)swi(3);
        lVar2 = (*pcVar1)();
        return lVar2;
      }
      pcVar1 = (code *)swi(3);
      lVar2 = (*pcVar1)();
      return lVar2;
    }
  }
  return lVar2;
}

