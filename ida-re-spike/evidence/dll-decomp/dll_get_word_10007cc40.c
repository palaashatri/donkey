// requested: get_word
// resolved: get_word @ 10007cc40


undefined2 get_word(longlong param_1)

{
  undefined8 *puVar1;
  undefined1 uVar2;
  undefined1 uVar3;
  char cVar4;
  
                    /* 0x7cc40  845  get_word */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  uVar2 = FUN_10006cb30();
  uVar3 = FUN_10006cb30(puVar1,*(ulonglong *)(puVar1[3] + 0x10) & param_1 + 1U);
  cVar4 = FUN_1001da1c0(*puVar1,3,0x20);
  if (cVar4 == '\0') {
    return CONCAT11(uVar3,uVar2);
  }
  return CONCAT11(uVar2,uVar3);
}

