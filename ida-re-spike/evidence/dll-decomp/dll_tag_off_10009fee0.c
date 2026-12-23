// requested: tag_off
// resolved: tag_off @ 10009fee0


undefined1 * tag_off(undefined1 *param_1,undefined1 *param_2,undefined1 param_3)

{
  code *pcVar1;
  undefined1 *puVar2;
  undefined1 *puVar3;
  undefined1 *puVar4;
  
                    /* 0x9fee0  1761  tag_off */
  if ((longlong)param_2 - (longlong)param_1 < 0) {
    if (under_debugger == '\0') {
      interr(0x4c9);
      pcVar1 = (code *)swi(3);
      puVar2 = (undefined1 *)(*pcVar1)();
      return puVar2;
    }
    pcVar1 = (code *)swi(3);
    puVar2 = (undefined1 *)(*pcVar1)();
    return puVar2;
  }
  if (param_1 < param_2) {
    *param_1 = 2;
    puVar2 = param_2 + -1;
    puVar3 = param_1 + 1;
    if ((param_1 + 1 < param_2) || (*puVar2 = 0, puVar3 = puVar2, puVar2 < param_2)) {
      *puVar3 = param_3;
      puVar4 = puVar3 + 1;
      if ((puVar3 + 1 < param_2) || (*puVar2 = 0, puVar4 = puVar2, puVar2 < param_2)) {
        *puVar4 = 0;
        return puVar4;
      }
      if (under_debugger == '\0') {
        interr(0x207);
        pcVar1 = (code *)swi(3);
        puVar2 = (undefined1 *)(*pcVar1)();
        return puVar2;
      }
      pcVar1 = (code *)swi(3);
      puVar2 = (undefined1 *)(*pcVar1)();
      return puVar2;
    }
  }
  if (under_debugger == '\0') {
    interr(0x206);
    pcVar1 = (code *)swi(3);
    puVar2 = (undefined1 *)(*pcVar1)();
    return puVar2;
  }
  pcVar1 = (code *)swi(3);
  puVar2 = (undefined1 *)(*pcVar1)();
  return puVar2;
}

