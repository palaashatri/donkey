// requested: get_32bit
// resolved: get_32bit @ 10007c300


ulonglong get_32bit(longlong param_1,undefined8 param_2,undefined8 param_3,undefined8 param_4)

{
  undefined8 *puVar1;
  byte bVar2;
  byte bVar3;
  char cVar4;
  undefined2 uVar5;
  ushort uVar6;
  ulonglong uVar7;
  ulonglong unaff_RBX;
  uint uVar8;
  ushort uVar9;
  int iVar10;
  undefined8 unaff_RDI;
  uint in_stack_00000010;
  undefined8 uStackX_18;
  
                    /* 0x7c300  525  get_32bit */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  if (*(int *)(puVar1[2] + 0x10) == *(int *)(puVar1[2] + 0x14)) {
code_r0x00010007c33f:
    iVar10 = *(int *)(puVar1[2] + 0x10);
  }
  else {
    cVar4 = FUN_1000835c0(puVar1,param_1);
    if (cVar4 == '\x02') goto code_r0x00010007c33f;
    iVar10 = *(int *)(puVar1[2] + 0x14);
  }
  if (iVar10 < 9) {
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
    return (ulonglong)uVar8;
  }
  if (0x10 < iVar10) {
    FUN_10006f6a0(puVar1,(longlong)register0x00000020 + 0x10,param_1);
    return (ulonglong)in_stack_00000010;
  }
  if (*(int *)(puVar1[2] + 0x10) != *(int *)(puVar1[2] + 0x14)) {
    cVar4 = FUN_1000835c0();
    if (cVar4 != '\x02') {
      iVar10 = *(int *)(puVar1[2] + 0x14);
      goto code_r0x00010006f98c;
    }
  }
  iVar10 = *(int *)(puVar1[2] + 0x10);
code_r0x00010006f98c:
  if (iVar10 < 9) {
    uVar6 = FUN_10006fa30(puVar1,param_1);
    return (ulonglong)uVar6;
  }
  FUN_10006f6a0(puVar1,&uStackX_18,param_1,param_4,unaff_RDI);
  FUN_10006f6a0(puVar1,(longlong)register0x00000020 + 8,
                *(ulonglong *)(puVar1[3] + 0x10) & param_1 + 1U);
  cVar4 = FUN_1001da1c0(*puVar1,3,0x20);
  if (cVar4 == '\0') {
    return unaff_RBX << ((byte)iVar10 & 0x3f) | uStackX_18;
  }
  return uStackX_18 << ((byte)iVar10 & 0x3f) | unaff_RBX;
}

