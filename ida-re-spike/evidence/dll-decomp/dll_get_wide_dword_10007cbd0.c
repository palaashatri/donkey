// requested: get_wide_dword
// resolved: get_wide_dword @ 10007cbd0


ulonglong get_wide_dword(longlong param_1)

{
  undefined8 *puVar1;
  char cVar2;
  uint uVar3;
  ulonglong uVar4;
  ulonglong uVar5;
  byte bVar6;
  int iVar7;
  
                    /* 0x7cbd0  842  get_wide_dword */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  if (*(int *)(puVar1[2] + 0x10) != *(int *)(puVar1[2] + 0x14)) {
    cVar2 = FUN_1000835c0();
    if (cVar2 != '\x02') {
      iVar7 = *(int *)(puVar1[2] + 0x14);
      goto code_r0x00010006f807;
    }
  }
  iVar7 = *(int *)(puVar1[2] + 0x10);
code_r0x00010006f807:
  if (iVar7 < 9) {
    uVar3 = FUN_10006d330(puVar1);
    return (ulonglong)uVar3;
  }
  bVar6 = (char)iVar7 * '\x02';
  uVar4 = FUN_10006f950(puVar1,param_1);
  uVar5 = FUN_10006f950(puVar1,*(ulonglong *)(puVar1[3] + 0x10) & param_1 + 2U);
  cVar2 = FUN_1001da1c0(*puVar1,3,0x20);
  if (cVar2 == '\0') {
    uVar5 = uVar5 << (bVar6 & 0x3f);
  }
  else {
    uVar4 = uVar4 << (bVar6 & 0x3f);
  }
  return uVar4 | uVar5;
}

