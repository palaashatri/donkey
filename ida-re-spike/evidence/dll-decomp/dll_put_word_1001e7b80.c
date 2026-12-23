// requested: put_word
// resolved: put_word @ 1001e7b80


bool put_word(longlong param_1,ulonglong param_2)

{
  undefined8 *puVar1;
  ulonglong uVar2;
  undefined4 uVar3;
  byte bVar4;
  char cVar5;
  int iVar6;
  ulonglong uVar7;
  
                    /* 0x1e7b80  1333  put_word */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  bVar4 = FUN_1000739b0();
  uVar7 = param_2 >> (bVar4 & 0x3f);
  cVar5 = FUN_1001da1c0(*puVar1,3,0x20);
  uVar2 = uVar7;
  if (cVar5 == '\0') {
    uVar2 = param_2;
  }
  FUN_100075c50(puVar1,param_1,uVar2 & 0xffffffff);
  uVar3 = (undefined4)param_2;
  if (cVar5 == '\0') {
    uVar3 = (undefined4)uVar7;
  }
  iVar6 = FUN_10007a960(puVar1,param_1 + 1,uVar3,3);
  return iVar6 != 0;
}

