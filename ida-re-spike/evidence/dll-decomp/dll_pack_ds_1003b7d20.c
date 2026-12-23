// requested: pack_ds
// resolved: pack_ds @ 1003b7d20


longlong pack_ds(longlong param_1,ulonglong param_2,undefined *param_3,ulonglong param_4)

{
  code *pcVar1;
  longlong lVar2;
  undefined *puVar3;
  ulonglong uVar4;
  
                    /* 0x3b7d20  1262  pack_ds */
  if (-1 < (longlong)(param_2 - param_1)) {
    puVar3 = &UNK_10198f3cf;
    if (param_3 != (undefined *)0x0) {
      puVar3 = param_3;
    }
    if (param_4 == 0) {
      param_4 = func_0x0001015f0e20(puVar3);
    }
    uVar4 = (param_2 - param_1) - 5;
    if (param_1 + param_4 <= param_2) {
      uVar4 = param_4;
    }
    lVar2 = pack_dd(param_1,param_2,uVar4 & 0xffffffff);
    func_0x0001015f0de4(lVar2,puVar3,uVar4);
    return uVar4 + lVar2;
  }
  if (under_debugger == '\0') {
    interr(0x4c9);
    pcVar1 = (code *)swi(3);
    lVar2 = (*pcVar1)();
    return lVar2;
  }
  pcVar1 = (code *)swi(3);
  lVar2 = (*pcVar1)();
  return lVar2;
}

