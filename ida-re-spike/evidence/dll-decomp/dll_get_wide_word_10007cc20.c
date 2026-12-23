// requested: get_wide_word
// resolved: get_wide_word @ 10007cc20


ulonglong get_wide_word(longlong param_1)

{
  undefined8 *puVar1;
  char cVar2;
  ushort uVar3;
  int iVar4;
  ulonglong uStackX_8;
  ulonglong uStackX_18;
  
                    /* 0x7cc20  844  get_wide_word */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  if (*(int *)(puVar1[2] + 0x10) != *(int *)(puVar1[2] + 0x14)) {
    cVar2 = FUN_1000835c0();
    if (cVar2 != '\x02') {
      iVar4 = *(int *)(puVar1[2] + 0x14);
      goto code_r0x00010006f98c;
    }
  }
  iVar4 = *(int *)(puVar1[2] + 0x10);
code_r0x00010006f98c:
  if (iVar4 < 9) {
    uVar3 = FUN_10006fa30(puVar1,param_1);
    return (ulonglong)uVar3;
  }
  FUN_10006f6a0(puVar1,&uStackX_18,param_1);
  FUN_10006f6a0(puVar1,&uStackX_8,*(ulonglong *)(puVar1[3] + 0x10) & param_1 + 1U);
  cVar2 = FUN_1001da1c0(*puVar1,3,0x20);
  if (cVar2 == '\0') {
    return uStackX_8 << ((byte)iVar4 & 0x3f) | uStackX_18;
  }
  return uStackX_18 << ((byte)iVar4 & 0x3f) | uStackX_8;
}

