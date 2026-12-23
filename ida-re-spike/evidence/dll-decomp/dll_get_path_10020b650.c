// requested: get_path
// resolved: get_path @ 10020b650


undefined * get_path(int param_1)

{
  code *pcVar1;
  undefined8 *puVar2;
  undefined *puVar3;
  
                    /* 0x20b650  737  get_path */
  if (param_1 == 0) {
    puVar2 = puRam0000000101fddb40;
  }
  else if (param_1 == 1) {
    puVar2 = puRam0000000101fddb40 + 3;
  }
  else {
    if (param_1 != 2) {
      if (under_debugger == '\0') {
        interr(0x5bd);
        pcVar1 = (code *)swi(3);
        puVar3 = (undefined *)(*pcVar1)();
        return puVar3;
      }
      pcVar1 = (code *)swi(3);
      puVar3 = (undefined *)(*pcVar1)();
      return puVar3;
    }
    puVar2 = puRam0000000101fddb40 + 6;
  }
  if (puVar2[1] == 0) {
    return &UNK_10198c24b;
  }
  return (undefined *)*puVar2;
}

