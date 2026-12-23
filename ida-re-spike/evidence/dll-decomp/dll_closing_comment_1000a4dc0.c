// requested: closing_comment
// resolved: closing_comment @ 1000a4dc0


longlong closing_comment(void)

{
  char *pcVar1;
  char cVar2;
  longlong *plVar3;
  code *pcVar4;
  longlong lVar5;
  char *pcVar6;
  
                    /* 0xa4dc0  185  closing_comment */
  plVar3 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  lVar5 = *(longlong *)(*plVar3 + 0x5d8);
  if (*(char *)(lVar5 + 0x45) == '\0') {
    *(undefined1 *)(lVar5 + 0x30) = 0;
    *(undefined1 *)(lVar5 + 0x45) = 1;
    if (*(longlong *)(plVar3[4] + 0x150) != 0) {
      pcVar1 = (char *)(lVar5 + 0x44);
      if (pcVar1 <= (char *)(lVar5 + 0x30)) {
        if (under_debugger == '\0') {
          interr(0x206);
          pcVar4 = (code *)swi(3);
          lVar5 = (*pcVar4)();
          return lVar5;
        }
        pcVar4 = (code *)swi(3);
        lVar5 = (*pcVar4)();
        return lVar5;
      }
      *(char *)(lVar5 + 0x30) = ' ';
      pcVar6 = (char *)(lVar5 + 0x31);
      if (pcVar1 <= pcVar6) {
        pcVar6 = (char *)(lVar5 + 0x43);
        *pcVar6 = '\0';
        if (pcVar1 <= pcVar6) {
          if (under_debugger == '\0') {
            interr(0x208);
            pcVar4 = (code *)swi(3);
            lVar5 = (*pcVar4)();
            return lVar5;
          }
          pcVar4 = (code *)swi(3);
          lVar5 = (*pcVar4)();
          return lVar5;
        }
      }
      pcVar1 = *(char **)(plVar3[4] + 0x150);
      for (; pcVar6 != (char *)(lVar5 + 0x43); pcVar6 = pcVar6 + 1) {
        cVar2 = *pcVar1;
        pcVar1 = pcVar1 + 1;
        *pcVar6 = cVar2;
        if (cVar2 == '\0') goto code_r0x0001000a4e58;
      }
      *pcVar6 = '\0';
    }
  }
code_r0x0001000a4e58:
  return lVar5 + 0x30;
}

