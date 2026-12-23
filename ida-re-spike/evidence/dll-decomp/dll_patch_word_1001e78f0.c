// requested: patch_word
// resolved: patch_word @ 1001e78f0


byte patch_word(ulonglong param_1,ulonglong param_2)

{
  undefined8 *puVar1;
  byte bVar2;
  char cVar3;
  byte bVar4;
  ulonglong uVar5;
  ulonglong uVar6;
  
                    /* 0x1e78f0  1290  patch_word */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  bVar2 = FUN_1000739b0();
  uVar6 = param_2 >> (bVar2 & 0x3f);
  cVar3 = FUN_1001da1c0(*puVar1,3,0x20);
  if (cVar3 == '\0') {
    bVar2 = FUN_1001e4f10(puVar1,param_1,param_2 & 0xffffffff);
    uVar5 = 0xffffffff;
    if (*(int *)(puVar1[3] + 0x18) == 8) {
      uVar5 = 0xfffffffffffffffe;
    }
    if (param_1 < uVar5) {
      bVar4 = FUN_1001e4f10(puVar1,param_1 + 1,uVar6 & 0xffffffff);
      return bVar4 | bVar2;
    }
  }
  else {
    bVar2 = FUN_1001e4f10(puVar1,param_1,uVar6 & 0xffffffff);
    uVar6 = 0xffffffff;
    if (*(int *)(puVar1[3] + 0x18) == 8) {
      uVar6 = 0xfffffffffffffffe;
    }
    if (param_1 < uVar6) {
      bVar4 = FUN_1001e4f10(puVar1,param_1 + 1,param_2 & 0xffffffff);
      return bVar4 | bVar2;
    }
  }
  return bVar2;
}

