// requested: remove_srclang_parser
// resolved: remove_srclang_parser @ 1002b44d0


undefined8 remove_srclang_parser(longlong param_1)

{
  longlong lVar1;
  code *pcVar2;
  ulonglong uVar3;
  undefined8 uVar4;
  longlong *plVar5;
  undefined8 uVar6;
  
                    /* 0x2b44d0  1562  remove_srclang_parser */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x740);
  uVar4 = *(undefined8 *)(lVar1 + 8);
  qmutex_lock(uVar4);
  uVar6 = 0;
  uVar3 = 0;
  if (*(ulonglong *)(lVar1 + 0x20) != 0) {
    plVar5 = *(longlong **)(lVar1 + 0x18);
    do {
      if (*plVar5 == param_1) {
        if (uVar3 == *(ulonglong *)(lVar1 + 0x10)) {
          *(undefined8 *)(lVar1 + 0x10) = 0;
        }
        if ((*(int *)(param_1 + 0xc) != 0) && (cRam0000000101fe60f8 == '\0')) {
          if (under_debugger == '\0') {
            interr(0x829);
            pcVar2 = (code *)swi(3);
            uVar4 = (*pcVar2)();
            return uVar4;
          }
          pcVar2 = (code *)swi(3);
          uVar4 = (*pcVar2)();
          return uVar4;
        }
        (*(longlong **)(lVar1 + 0x18))[uVar3] = 0;
        uVar6 = 1;
        break;
      }
      uVar3 = uVar3 + 1;
      plVar5 = plVar5 + 1;
    } while (uVar3 < *(ulonglong *)(lVar1 + 0x20));
  }
  qmutex_unlock(uVar4);
  return uVar6;
}

