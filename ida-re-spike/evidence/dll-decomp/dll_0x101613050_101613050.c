// requested: 0x101613050
// resolved: FUN_101613050 @ 101613050


ulonglong FUN_101613050(undefined8 param_1,longlong *param_2,int param_3)

{
  longlong lVar1;
  longlong lVar2;
  ushort uVar3;
  ushort uVar4;
  longlong lVar5;
  code *pcVar6;
  int iVar7;
  uint uVar8;
  ulonglong uVar9;
  ushort *puVar10;
  int iVar11;
  uint uVar12;
  
  lVar5 = *param_2;
  uVar12 = 0;
  iVar11 = 1;
  if (1 < param_3) {
    puVar10 = (ushort *)(lVar5 + 10);
    do {
      uVar3 = puVar10[3];
      uVar8 = *(uint *)(lVar5 + -8);
      if (uVar8 <= uVar3) {
code_r0x000101613148:
        FUN_101606630();
        pcVar6 = (code *)swi(3);
        uVar9 = (*pcVar6)();
        return uVar9;
      }
      uVar4 = *(ushort *)((ulonglong)uVar3 + lVar5);
      lVar1 = (ulonglong)uVar3 + lVar5;
      if ((uVar8 <= uVar4 + 3 + (uint)uVar3) ||
         (uVar8 <= uVar4 + 3 + (uint)*(ushort *)(lVar1 + 2 + (ulonglong)uVar4) + (uint)uVar3))
      goto code_r0x000101613148;
      uVar3 = *puVar10;
      if (uVar8 <= uVar3) goto code_r0x000101613148;
      uVar4 = *(ushort *)((ulonglong)uVar3 + lVar5);
      lVar2 = (ulonglong)uVar3 + lVar5;
      if ((uVar8 <= uVar4 + 3 + (uint)uVar3) ||
         (uVar8 <= uVar4 + 3 + (uint)*(ushort *)((ulonglong)uVar4 + 2 + lVar2) + (uint)uVar3))
      goto code_r0x000101613148;
      iVar7 = FUN_1016120f0(lVar2,lVar1);
      if (-1 < iVar7) {
        uVar8 = 0x80;
        if (iVar7 == 0) {
          uVar8 = 0x100;
        }
        uVar12 = uVar12 | uVar8;
      }
      iVar11 = iVar11 + 1;
      puVar10 = puVar10 + 3;
    } while (iVar11 < param_3);
  }
  return (ulonglong)uVar12;
}

