// requested: alloc_type_ordinals
// resolved: alloc_type_ordinals @ 100284c10


ulonglong alloc_type_ordinals(longlong param_1,int param_2)

{
  uint uVar1;
  uint uVar2;
  undefined8 *puVar3;
  longlong lVar4;
  code *pcVar5;
  longlong lVar6;
  ulonglong uVar7;
  uint uVar8;
  uint uVar9;
  
                    /* 0x284c10  41  alloc_type_ordinals */
  puVar3 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  if (param_1 == 0) {
    param_1 = puVar3[1];
  }
  if (((param_2 < 1) || (lVar4 = *(longlong *)(param_1 + 0x40), lVar4 == 0)) ||
     ((*(byte *)(lVar4 + 8) & 2) == 0)) {
    return 0;
  }
  *(uint *)(param_1 + 0x20) = *(uint *)(param_1 + 0x20) | 0x40;
  FUN_10027e190(*puVar3,lVar4,param_2);
  uVar2 = *(uint *)(lVar4 + 0x30);
  lVar6 = *(longlong *)(lVar4 + 0x28);
  uVar9 = 1;
  if (uVar2 != 0) {
    uVar9 = uVar2;
  }
  uVar1 = uVar9 + param_2;
  uVar8 = uVar1 + 0x3f & 0xffffffc0;
  if (uVar8 == (uVar2 + 0x3f & 0xffffffc0)) {
code_r0x0001002788a3:
    if (uVar2 < uVar1) {
      func_0x0001015f0dcc(lVar6 + (ulonglong)uVar2 * 4,0xffffffff,(ulonglong)(uVar1 - uVar2) << 2);
    }
    *(longlong *)(lVar4 + 0x28) = lVar6;
    *(uint *)(lVar4 + 0x30) = uVar1;
    return (ulonglong)uVar9;
  }
  if ((ulonglong)uVar8 <= (ulonglong)uVar8 * 4) {
    lVar6 = qrealloc(lVar6);
    if (lVar6 != 0) goto code_r0x0001002788a3;
  }
  FUN_1000743d0(&UNK_1019b3968);
  pcVar5 = (code *)swi(3);
  uVar7 = (*pcVar5)();
  return uVar7;
}

