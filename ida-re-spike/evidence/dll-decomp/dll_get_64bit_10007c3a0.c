// requested: get_64bit
// resolved: get_64bit @ 10007c3a0


ulonglong get_64bit(longlong param_1)

{
  undefined8 *puVar1;
  char cVar2;
  undefined4 uVar3;
  undefined4 uVar4;
  uint uVar5;
  ulonglong uVar6;
  ulonglong uVar7;
  byte bVar8;
  int iVar9;
  undefined8 unaff_RDI;
  ulonglong in_stack_00000010;
  undefined1 auStackX_22 [6];
  
                    /* 0x7c3a0  526  get_64bit */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  if (*(int *)(puVar1[2] + 0x10) == *(int *)(puVar1[2] + 0x14)) {
code_r0x00010007c3df:
    iVar9 = *(int *)(puVar1[2] + 0x10);
  }
  else {
    cVar2 = FUN_1000835c0(puVar1,param_1);
    if (cVar2 == '\x02') goto code_r0x00010007c3df;
    iVar9 = *(int *)(puVar1[2] + 0x14);
  }
  if (iVar9 < 9) {
    uVar3 = FUN_10006d330();
    uVar4 = FUN_10006d330(puVar1,*(ulonglong *)(puVar1[3] + 0x10) & param_1 + 4U,puVar1[3],
                          param_1 + 4U,unaff_RDI);
    cVar2 = FUN_1001da1c0(*puVar1,3,0x20);
    if (cVar2 == '\0') {
      return CONCAT44(uVar4,uVar3);
    }
    return CONCAT44(uVar3,uVar4);
  }
  if (0x10 < iVar9) {
    FUN_10006f6a0(puVar1,auStackX_22 + -0x12,param_1);
    return in_stack_00000010;
  }
  if (*(int *)(puVar1[2] + 0x10) != *(int *)(puVar1[2] + 0x14)) {
    cVar2 = FUN_1000835c0();
    if (cVar2 != '\x02') {
      iVar9 = *(int *)(puVar1[2] + 0x14);
      goto code_r0x00010006f807;
    }
  }
  iVar9 = *(int *)(puVar1[2] + 0x10);
code_r0x00010006f807:
  if (iVar9 < 9) {
    uVar5 = FUN_10006d330(puVar1);
    return (ulonglong)uVar5;
  }
  bVar8 = (char)iVar9 * '\x02';
  uVar6 = FUN_10006f950(puVar1,param_1);
  uVar7 = FUN_10006f950(puVar1,*(ulonglong *)(puVar1[3] + 0x10) & param_1 + 2U);
  cVar2 = FUN_1001da1c0(*puVar1,3,0x20);
  if (cVar2 == '\0') {
    uVar7 = uVar7 << (bVar8 & 0x3f);
  }
  else {
    uVar6 = uVar6 << (bVar8 & 0x3f);
  }
  return uVar6 | uVar7;
}

