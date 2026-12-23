// requested: get_selected_parser_name
// resolved: get_selected_parser_name @ 1002b40a0


undefined8 get_selected_parser_name(longlong *param_1)

{
  longlong lVar1;
  ulonglong uVar2;
  code *pcVar3;
  longlong lVar4;
  undefined8 uVar5;
  
                    /* 0x2b40a0  779  get_selected_parser_name */
  if (param_1 != (longlong *)0x0) {
    lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x740);
    uVar2 = *(ulonglong *)(lVar1 + 0x10);
    if (*(ulonglong *)(lVar1 + 0x20) <= uVar2) {
      if (under_debugger == '\0') {
        interr(0xd56);
        pcVar3 = (code *)swi(3);
        uVar5 = (*pcVar3)();
        return uVar5;
      }
      pcVar3 = (code *)swi(3);
      uVar5 = (*pcVar3)();
      return uVar5;
    }
    if (uVar2 == 0) {
      if (*param_1 != 0) {
        param_1[1] = 0;
        func_0x0001003afc60();
        *param_1 = 0;
        param_1[2] = 0;
        return 1;
      }
    }
    else {
      lVar1 = *(longlong *)(*(longlong *)(lVar1 + 0x18) + uVar2 * 8);
      if (lVar1 == 0) {
        if (under_debugger == '\0') {
          interr(0xd57);
          pcVar3 = (code *)swi(3);
          uVar5 = (*pcVar3)();
          return uVar5;
        }
        pcVar3 = (code *)swi(3);
        uVar5 = (*pcVar3)();
        return uVar5;
      }
      lVar1 = *(longlong *)(lVar1 + 0x10);
      if (lVar1 != 0) {
        lVar4 = func_0x0001015f0e20(lVar1);
        if (lVar4 != 0) {
          FUN_10002b4d0(param_1,lVar1,lVar4);
          return 1;
        }
      }
      param_1[1] = 0;
    }
  }
  return 1;
}

