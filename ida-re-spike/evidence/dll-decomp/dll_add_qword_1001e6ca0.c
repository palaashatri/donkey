// requested: add_qword
// resolved: add_qword @ 1001e6ca0


bool add_qword(longlong param_1,longlong param_2)

{
  undefined8 *puVar1;
  ulonglong uVar2;
  undefined4 uVar3;
  char cVar4;
  byte bVar5;
  int iVar6;
  longlong lVar7;
  ulonglong uVar8;
  ulonglong uVar9;
  
                    /* 0x1e6ca0  21  add_qword */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  lVar7 = FUN_10006e4e0(puVar1,param_1);
  uVar8 = param_2 + lVar7;
  cVar4 = FUN_1001da1c0(*puVar1,3,0x20);
  if (cVar4 == '\0') {
    FUN_1001e5800(puVar1,param_1,uVar8);
    bVar5 = FUN_1000739b0(puVar1,param_1);
    uVar8 = uVar8 >> ((bVar5 & 0xf) << 2);
  }
  else {
    bVar5 = FUN_1000739b0();
    FUN_1001e5800(puVar1,param_1,uVar8 >> ((bVar5 & 0xf) << 2));
  }
  lVar7 = param_1 + 4;
  cVar4 = FUN_1001da1c0(*puVar1,3,0x20);
  if (cVar4 == '\0') {
    FUN_1001e5940(puVar1,lVar7,uVar8);
    cVar4 = FUN_1000739b0(puVar1,lVar7);
    uVar8 = uVar8 >> (cVar4 * '\x02' & 0x3fU);
  }
  else {
    cVar4 = FUN_1000739b0();
    FUN_1001e5940(puVar1,lVar7,uVar8 >> (cVar4 * '\x02' & 0x3fU));
  }
  bVar5 = FUN_1000739b0();
  uVar9 = uVar8 >> (bVar5 & 0x3f);
  cVar4 = FUN_1001da1c0(*puVar1,3,0x20);
  uVar2 = uVar9;
  if (cVar4 == '\0') {
    uVar2 = uVar8;
  }
  FUN_100075c50(puVar1,param_1 + 6,uVar2 & 0xffffffff);
  uVar3 = (undefined4)uVar8;
  if (cVar4 == '\0') {
    uVar3 = (undefined4)uVar9;
  }
  iVar6 = FUN_10007a960(puVar1,param_1 + 7,uVar3,3);
  return iVar6 != 0;
}

