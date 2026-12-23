// requested: add_word
// resolved: add_word @ 1001e6cf0


bool add_word(longlong param_1,longlong param_2)

{
  ulonglong uVar1;
  undefined8 *puVar2;
  ulonglong uVar3;
  undefined4 uVar4;
  byte bVar5;
  char cVar6;
  int iVar7;
  longlong lVar8;
  ulonglong uVar9;
  
                    /* 0x1e6cf0  35  add_word */
  puVar2 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  lVar8 = FUN_10006f950(puVar2,param_1);
  uVar1 = param_2 + lVar8;
  bVar5 = FUN_1000739b0();
  uVar9 = uVar1 >> (bVar5 & 0x3f);
  cVar6 = FUN_1001da1c0(*puVar2,3,0x20);
  uVar3 = uVar9;
  if (cVar6 == '\0') {
    uVar3 = uVar1;
  }
  FUN_100075c50(puVar2,param_1,uVar3 & 0xffffffff);
  uVar4 = (undefined4)uVar1;
  if (cVar6 == '\0') {
    uVar4 = (undefined4)uVar9;
  }
  iVar7 = FUN_10007a960(puVar2,param_1 + 1,uVar4,3);
  return iVar7 != 0;
}

