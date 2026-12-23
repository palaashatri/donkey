// requested: get_qword
// resolved: get_qword @ 10007c960


undefined8 get_qword(longlong param_1)

{
  undefined8 *puVar1;
  char cVar2;
  undefined4 uVar3;
  undefined4 uVar4;
  
                    /* 0x7c960  757  get_qword */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  uVar3 = FUN_10006d330();
  uVar4 = FUN_10006d330(puVar1,*(ulonglong *)(puVar1[3] + 0x10) & param_1 + 4U);
  cVar2 = FUN_1001da1c0(*puVar1,3,0x20);
  if (cVar2 == '\0') {
    return CONCAT44(uVar4,uVar3);
  }
  return CONCAT44(uVar3,uVar4);
}

