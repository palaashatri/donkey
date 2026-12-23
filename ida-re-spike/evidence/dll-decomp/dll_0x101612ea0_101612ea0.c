// requested: 0x101612ea0
// resolved: FUN_101612ea0 @ 101612ea0


ulonglong FUN_101612ea0(undefined8 param_1,longlong *param_2,int param_3)

{
  ushort uVar1;
  ushort uVar2;
  ushort uVar3;
  uint uVar4;
  longlong lVar5;
  code *pcVar6;
  uint uVar7;
  byte *pbVar8;
  ulonglong uVar9;
  int iVar10;
  int iVar11;
  longlong lVar12;
  ushort *puVar13;
  ulonglong uVar14;
  uint uVar15;
  ulonglong uVar16;
  uint uVar17;
  ulonglong uVar18;
  int iVar19;
  
  lVar5 = *param_2;
  uVar15 = 0;
  iVar19 = 1;
  puVar13 = (ushort *)(lVar5 + 0xc);
  if (1 < param_3) {
    uVar4 = *(uint *)(lVar5 + -8);
    do {
      uVar1 = puVar13[-1];
      uVar9 = (ulonglong)uVar1;
      uVar2 = puVar13[-3];
      if (uVar4 <= uVar1) {
code_r0x00010161304a:
        FUN_101606630();
        pcVar6 = (code *)swi(3);
        uVar9 = (*pcVar6)();
        return uVar9;
      }
      uVar3 = *(ushort *)(uVar9 + lVar5);
      if ((uVar4 <= uVar3 + 3 + (uint)uVar1) ||
         (uVar17 = (uint)uVar3,
         uVar4 <= *(ushort *)(uVar3 + uVar9 + 2 + lVar5) + 3 + uVar17 + (uint)uVar1))
      goto code_r0x00010161304a;
      if (*(ushort *)(uVar9 + lVar5 + 2 + (ulonglong)uVar3) + 4 + (uint)uVar2 + uVar17 < 0x60e) {
        if (uVar2 <= *puVar13) {
          uVar1 = puVar13[2];
          uVar16 = (ulonglong)uVar1;
          if (uVar4 <= uVar1) goto code_r0x00010161304a;
          uVar3 = *(ushort *)(uVar16 + lVar5);
          uVar18 = (ulonglong)uVar3;
          if ((uVar4 <= uVar3 + 3 + (uint)uVar1) ||
             (uVar4 <= *(ushort *)(uVar18 + uVar16 + 2 + lVar5) + 3 + (uint)uVar3 + (uint)uVar1))
          goto code_r0x00010161304a;
          uVar7 = (uint)*puVar13 - (uint)uVar2;
          uVar17 = uVar17 - uVar7;
          if (-1 < (int)uVar17) {
            uVar14 = (ulonglong)(int)uVar17;
            iVar10 = 1;
            if (uVar18 <= uVar14) {
              uVar17 = (uint)uVar3;
            }
            pbVar8 = (byte *)((ulonglong)uVar7 + 2 + uVar9 + lVar5);
            if (0 < (int)uVar17) {
              lVar12 = (uVar16 + lVar5) - (longlong)pbVar8;
              do {
                if (*pbVar8 != pbVar8[lVar12 + 2]) {
                  iVar11 = -iVar10;
                  if (pbVar8[lVar12 + 2] <= *pbVar8) {
                    iVar11 = iVar10;
                  }
                  goto code_r0x000101613004;
                }
                iVar10 = iVar10 + 1;
                pbVar8 = pbVar8 + 1;
              } while (iVar10 <= (int)uVar17);
            }
            if (uVar14 == uVar18) {
              iVar11 = 0;
            }
            else {
              iVar11 = iVar10;
              if (uVar14 <= uVar18) {
                iVar11 = -iVar10;
              }
code_r0x000101613004:
              if (iVar11 < 0) goto code_r0x000101613019;
            }
            uVar17 = 0x80;
            if (iVar11 == 0) {
              uVar17 = 0x100;
            }
            uVar15 = uVar15 | uVar17;
          }
        }
      }
      else {
        uVar15 = uVar15 | 0x4000;
      }
code_r0x000101613019:
      iVar19 = iVar19 + 1;
      puVar13 = puVar13 + 3;
    } while (iVar19 < param_3);
  }
  return (ulonglong)uVar15;
}

