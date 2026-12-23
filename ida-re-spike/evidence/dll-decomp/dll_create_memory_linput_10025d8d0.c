// requested: create_memory_linput
// resolved: create_memory_linput @ 10025d8d0


undefined4 * create_memory_linput(undefined8 param_1,longlong param_2)

{
  longlong lVar1;
  undefined8 *puVar2;
  undefined4 *puVar3;
  undefined4 uVar4;
  
                    /* 0x25d8d0  227  create_memory_linput */
  lVar1 = lRam0000000101fddb40;
  uVar4 = 0;
  if (*(longlong *)(lRam0000000101fddb40 + 0x250) == 0) {
    puVar3 = (undefined4 *)0x0;
  }
  else {
    puVar2 = (undefined8 *)FUN_1015ef998(0x28);
    if (puVar2 == (undefined8 *)0x0) {
      puVar2 = (undefined8 *)0x0;
    }
    else {
      lVar1 = *(longlong *)(lVar1 + 0x250);
      *puVar2 = &UNK_1019b2bb0;
      puVar2[3] = lVar1;
      puVar2[4] = param_1;
      puVar2[1] = param_2;
      if ((param_2 != 0) && (uVar4 = 0x400, (*(uint *)(lVar1 + 0x20) >> 0xe & 1) != 0)) {
        uVar4 = 0x100;
      }
      *(undefined4 *)(puVar2 + 2) = uVar4;
    }
    puVar3 = (undefined4 *)create_generic_linput(puVar2);
    if (puVar3 != (undefined4 *)0x0) {
      *puVar3 = 3;
    }
  }
  return puVar3;
}

