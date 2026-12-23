// requested: get_dword
// resolved: get_dword @ 10007c5f0


undefined4 get_dword(longlong param_1)

{
  undefined8 *puVar1;
  byte bVar2;
  byte bVar3;
  char cVar4;
  undefined2 uVar5;
  ushort uVar6;
  ulonglong uVar7;
  undefined4 uVar8;
  ushort uVar9;
  
                    /* 0x7c5f0  577  get_dword */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  uVar5 = FUN_10006fa30();
  uVar7 = param_1 + 2U & *(ulonglong *)(puVar1[3] + 0x10);
  bVar2 = FUN_10006cb30(puVar1,uVar7);
  uVar9 = (ushort)bVar2;
  bVar3 = FUN_10006cb30(puVar1,*(ulonglong *)(puVar1[3] + 0x10) & uVar7 + 1);
  uVar6 = (ushort)bVar3;
  cVar4 = FUN_1001da1c0(*puVar1,3,0x20);
  if (cVar4 == '\0') {
    uVar6 = (ushort)bVar3 << 8;
  }
  else {
    uVar9 = (ushort)bVar2 << 8;
  }
  cVar4 = FUN_1001da1c0(*puVar1,3,0x20);
  if (cVar4 == '\0') {
    uVar8 = CONCAT22(uVar9 | uVar6,uVar5);
  }
  else {
    uVar8 = CONCAT22(uVar5,uVar9 | uVar6);
  }
  return uVar8;
}

