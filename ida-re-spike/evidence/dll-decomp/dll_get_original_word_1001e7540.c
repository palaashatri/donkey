// requested: get_original_word
// resolved: get_original_word @ 1001e7540


ulonglong get_original_word(longlong param_1)

{
  undefined8 *puVar1;
  byte bVar2;
  char cVar3;
  ulonglong uVar4;
  ulonglong uVar5;
  
                    /* 0x1e7540  734  get_original_word */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  bVar2 = FUN_1000739b0();
  uVar4 = FUN_1001e4470(puVar1,param_1);
  uVar5 = FUN_1001e4470(puVar1,*(ulonglong *)(puVar1[3] + 0x10) & param_1 + 1U);
  cVar3 = FUN_1001da1c0(*puVar1,3,0x20);
  if (cVar3 == '\0') {
    uVar5 = uVar5 << (bVar2 & 0x3f) | uVar4;
  }
  else {
    uVar5 = uVar4 << (bVar2 & 0x3f) | uVar5;
  }
  return uVar5;
}

