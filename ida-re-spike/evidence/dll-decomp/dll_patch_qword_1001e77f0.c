// requested: patch_qword
// resolved: patch_qword @ 1001e77f0


byte patch_qword(ulonglong param_1,ulonglong param_2)

{
  undefined8 *puVar1;
  byte bVar2;
  char cVar3;
  byte bVar4;
  ulonglong uVar5;
  ulonglong uVar6;
  
                    /* 0x1e77f0  1289  patch_qword */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  bVar2 = FUN_1000739b0(puVar1,param_1);
  uVar6 = param_2 >> ((bVar2 & 0xf) << 2);
  cVar3 = FUN_1001da1c0(*puVar1,3,0x20);
  if (cVar3 == '\0') {
    bVar2 = FUN_1001e5040(puVar1,param_1,param_2);
    uVar5 = 0xfffffffc;
    if (*(int *)(puVar1[3] + 0x18) == 8) {
      uVar5 = 0xfffffffffffffffb;
    }
    if (param_1 < uVar5) {
      bVar4 = FUN_1001e5040(puVar1,param_1 + 4,uVar6);
      return bVar4 | bVar2;
    }
  }
  else {
    bVar2 = FUN_1001e5040(puVar1,param_1,uVar6);
    uVar6 = 0xfffffffc;
    if (*(int *)(puVar1[3] + 0x18) == 8) {
      uVar6 = 0xfffffffffffffffb;
    }
    if (param_1 < uVar6) {
      bVar4 = FUN_1001e5040(puVar1,param_1 + 4,param_2);
      return bVar4 | bVar2;
    }
  }
  return bVar2;
}

