// requested: patch_dword
// resolved: patch_dword @ 1001e77d0


byte patch_dword(ulonglong param_1,ulonglong param_2)

{
  undefined8 *puVar1;
  char cVar2;
  byte bVar3;
  byte bVar4;
  ulonglong uVar5;
  ulonglong uVar6;
  
                    /* 0x1e77d0  1287  patch_dword */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  cVar2 = FUN_1000739b0();
  uVar6 = param_2 >> (cVar2 * '\x02' & 0x3fU);
  cVar2 = FUN_1001da1c0(*puVar1,3,0x20);
  if (cVar2 == '\0') {
    bVar3 = FUN_1001e5130(puVar1,param_1,param_2);
    uVar5 = 0xfffffffe;
    if (*(int *)(puVar1[3] + 0x18) == 8) {
      uVar5 = 0xfffffffffffffffd;
    }
    if (param_1 < uVar5) {
      bVar4 = FUN_1001e5130(puVar1,param_1 + 2,uVar6);
      return bVar4 | bVar3;
    }
  }
  else {
    bVar3 = FUN_1001e5130(puVar1,param_1,uVar6);
    uVar6 = 0xfffffffe;
    if (*(int *)(puVar1[3] + 0x18) == 8) {
      uVar6 = 0xfffffffffffffffd;
    }
    if (param_1 < uVar6) {
      bVar4 = FUN_1001e5130(puVar1,param_1 + 2,param_2);
      return bVar4 | bVar3;
    }
  }
  return bVar3;
}

