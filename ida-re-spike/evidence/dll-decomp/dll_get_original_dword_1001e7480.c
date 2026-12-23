// requested: get_original_dword
// resolved: get_original_dword @ 1001e7480


ulonglong get_original_dword(longlong param_1)

{
  undefined8 *puVar1;
  char cVar2;
  byte bVar3;
  char cVar4;
  ulonglong uVar5;
  ulonglong uVar6;
  ulonglong uVar7;
  
                    /* 0x1e7480  732  get_original_dword */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  cVar2 = FUN_1000739b0();
  uVar5 = FUN_1001e45f0(puVar1,param_1);
  uVar7 = param_1 + 2U & *(ulonglong *)(puVar1[3] + 0x10);
  bVar3 = FUN_1000739b0(puVar1,uVar7);
  uVar6 = FUN_1001e4470(puVar1,uVar7);
  uVar7 = FUN_1001e4470(puVar1,*(ulonglong *)(puVar1[3] + 0x10) & uVar7 + 1);
  cVar4 = FUN_1001da1c0(*puVar1,3,0x20);
  if (cVar4 == '\0') {
    uVar7 = uVar7 << (bVar3 & 0x3f);
  }
  else {
    uVar6 = uVar6 << (bVar3 & 0x3f);
  }
  cVar4 = FUN_1001da1c0(*puVar1,3,0x20);
  if (cVar4 == '\0') {
    uVar5 = (uVar6 | uVar7) << (cVar2 * '\x02' & 0x3fU) | uVar5;
  }
  else {
    uVar5 = uVar5 << (cVar2 * '\x02' & 0x3fU) | uVar6 | uVar7;
  }
  return uVar5;
}

