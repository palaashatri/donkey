// requested: put_qword
// resolved: put_qword @ 1001e7b60


bool put_qword(longlong param_1,ulonglong param_2)

{
  longlong lVar1;
  undefined8 *puVar2;
  ulonglong uVar3;
  undefined4 uVar4;
  char cVar5;
  byte bVar6;
  int iVar7;
  ulonglong uVar8;
  
                    /* 0x1e7b60  1331  put_qword */
  puVar2 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  cVar5 = FUN_1001da1c0(*puVar2,3,0x20);
  if (cVar5 == '\0') {
    FUN_1001e5800(puVar2,param_1,param_2);
    bVar6 = FUN_1000739b0(puVar2,param_1);
    param_2 = param_2 >> ((bVar6 & 0xf) << 2);
  }
  else {
    bVar6 = FUN_1000739b0();
    FUN_1001e5800(puVar2,param_1,param_2 >> ((bVar6 & 0xf) << 2));
  }
  lVar1 = param_1 + 4;
  cVar5 = FUN_1001da1c0(*puVar2,3,0x20);
  if (cVar5 == '\0') {
    FUN_1001e5940(puVar2,lVar1,param_2);
    cVar5 = FUN_1000739b0(puVar2,lVar1);
    param_2 = param_2 >> (cVar5 * '\x02' & 0x3fU);
  }
  else {
    cVar5 = FUN_1000739b0();
    FUN_1001e5940(puVar2,lVar1,param_2 >> (cVar5 * '\x02' & 0x3fU));
  }
  bVar6 = FUN_1000739b0();
  uVar8 = param_2 >> (bVar6 & 0x3f);
  cVar5 = FUN_1001da1c0(*puVar2,3,0x20);
  uVar3 = uVar8;
  if (cVar5 == '\0') {
    uVar3 = param_2;
  }
  FUN_100075c50(puVar2,param_1 + 6,uVar3 & 0xffffffff);
  uVar4 = (undefined4)param_2;
  if (cVar5 == '\0') {
    uVar4 = (undefined4)uVar8;
  }
  iVar7 = FUN_10007a960(puVar2,param_1 + 7,uVar4,3);
  return iVar7 != 0;
}

