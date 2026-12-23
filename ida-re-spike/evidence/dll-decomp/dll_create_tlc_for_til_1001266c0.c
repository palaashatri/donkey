// requested: create_tlc_for_til
// resolved: create_tlc_for_til @ 1001266c0


undefined8 * create_tlc_for_til(longlong param_1,byte param_2)

{
  code *pcVar1;
  undefined8 *puVar2;
  longlong lVar3;
  undefined8 uVar4;
  
                    /* 0x1266c0  247  create_tlc_for_til */
  if ((param_1 == 0) &&
     (param_1 = *(longlong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 8), param_1 == 0)) {
    if (under_debugger == '\0') {
      interr(0xc1e);
      pcVar1 = (code *)swi(3);
      puVar2 = (undefined8 *)(*pcVar1)();
      return puVar2;
    }
    pcVar1 = (code *)swi(3);
    puVar2 = (undefined8 *)(*pcVar1)();
    return puVar2;
  }
  if ((*(byte *)(param_1 + 0x20) & 0x10) == 0) {
    puVar2 = (undefined8 *)FUN_1015ef998();
    if (puVar2 == (undefined8 *)0x0) {
      puVar2 = (undefined8 *)0x0;
    }
    else {
      puVar2[1] = 0;
      puVar2[2] = 0;
      puVar2[3] = 0;
      puVar2[4] = 0;
      puVar2[5] = 0;
      puVar2[6] = 0;
      *(undefined4 *)(puVar2 + 7) = 1;
      puVar2[8] = 0;
      puVar2[9] = 0;
      puVar2[10] = 0;
      puVar2[0xb] = 0;
      puVar2[0xc] = 0;
      puVar2[0xd] = 0;
      *(ushort *)(puVar2 + 0xe) = (ushort)(param_2 | 2);
      *puVar2 = &UNK_101999b18;
      puVar2[0xf] = param_1;
      puVar2[0x10] = 0;
      *(undefined4 *)(puVar2 + 0x11) = 0;
    }
    lVar3 = FUN_100123470(*(undefined8 *)(lRam0000000101fddb40 + 0x658),puVar2);
    *(undefined4 *)(puVar2 + 0x11) = *(undefined4 *)(lVar3 + 0x20);
  }
  else {
    puVar2 = (undefined8 *)FUN_1015ef998();
    if (puVar2 == (undefined8 *)0x0) {
      puVar2 = (undefined8 *)0x0;
    }
    else {
      puVar2[1] = 0;
      puVar2[2] = 0;
      puVar2[3] = 0;
      puVar2[4] = 0;
      puVar2[5] = 0;
      puVar2[6] = 0;
      *(undefined4 *)(puVar2 + 7) = 1;
      puVar2[8] = 0;
      puVar2[9] = 0;
      puVar2[10] = 0;
      puVar2[0xb] = 0;
      puVar2[0xc] = 0;
      puVar2[0xd] = 0;
      *(ushort *)(puVar2 + 0xe) = (ushort)param_2;
      *puVar2 = &UNK_101999a78;
      puVar2[0xf] = param_1;
      puVar2[0x10] = 0;
      lVar3 = get_idati();
      if (param_1 == lVar3) {
        uVar4 = func_0x000100112250(0);
        puVar2[0x10] = uVar4;
      }
    }
  }
  return puVar2;
}

