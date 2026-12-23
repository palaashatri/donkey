// requested: bitrange_t_inject_using_bitrange
// resolved: bitrange_t_inject_using_bitrange @ 1003cc6b0


longlong bitrange_t_inject_using_bitrange
                   (ushort *param_1,longlong param_2,longlong param_3,byte *param_4,
                   ulonglong param_5,char param_6)

{
  ulonglong uVar1;
  byte *pbVar2;
  ushort uVar3;
  code *pcVar4;
  byte bVar5;
  int iVar6;
  uint uVar7;
  ulonglong uVar8;
  longlong lVar9;
  longlong lVar10;
  char cVar11;
  ulonglong uVar12;
  byte bVar13;
  int iVar14;
  uint uVar15;
  ulonglong uVar16;
  byte bVar17;
  ulonglong uVar18;
  uint uVar19;
  
                    /* 0x3cc6b0  99  bitrange_t_inject_using_bitrange */
  uVar3 = *param_1;
  uVar12 = (ulonglong)uVar3;
  uVar16 = param_3 * 8;
  if (param_1[1] != 0) {
    uVar16 = (ulonglong)param_1[1];
  }
  uVar18 = param_3 * 8 - 8;
  bVar13 = (byte)uVar3 & 7;
  uVar8 = uVar16 + 7 >> 3;
  uVar1 = uVar16 + uVar12;
  if (param_5 != uVar8) {
    return (uVar16 + 7 >> 0xb) << 8;
  }
  iVar14 = 1;
  uVar15 = (uint)(uVar3 >> 3);
  if (param_6 != '\0') {
    param_4 = param_4 + (param_5 - 1);
    iVar14 = -1;
    uVar15 = ((int)param_3 - uVar15) - 1;
  }
  if (uVar12 < uVar1) {
    uVar19 = (uint)uVar3;
    uVar8 = uVar12;
    lVar10 = (longlong)iVar14;
    do {
      uVar19 = uVar19 + 8;
      bVar17 = *param_4;
      pbVar2 = (byte *)((ulonglong)uVar15 + param_2);
      lVar9 = lVar10;
      if (uVar1 < uVar19) {
        lVar9 = 0;
        if (uVar8 <= uVar18) {
          lVar9 = lVar10;
        }
        iVar6 = 0;
        if (uVar8 <= uVar18) {
          iVar6 = iVar14;
        }
        bVar5 = *pbVar2 >> bVar13;
        if (((uVar3 & 7) != 0) && (iVar6 != 0)) {
          bVar5 = pbVar2[lVar9] << (8 - bVar13 & 0x1f) | bVar5;
        }
        uVar7 = (int)uVar1 - (int)uVar8;
        if (8 < uVar7) {
          if (under_debugger == '\0') {
            interr(0x46e);
            pcVar4 = (code *)swi(3);
            lVar10 = (*pcVar4)();
            return lVar10;
          }
          pcVar4 = (code *)swi(3);
          lVar10 = (*pcVar4)();
          return lVar10;
        }
        cVar11 = '\0';
        if (uVar7 < 8) {
          cVar11 = '\x01' << ((byte)uVar7 & 0x1f);
        }
        bVar17 = ~(cVar11 - 1U) & bVar5 | cVar11 - 1U & bVar17;
        iVar14 = iVar6;
      }
      bVar5 = ('\x01' << bVar13) - 1;
      *pbVar2 = bVar17 << bVar13 | bVar5 & *pbVar2;
      if (((uVar3 & 7) != 0) && (iVar14 != 0)) {
        pbVar2[lVar9] = ~bVar5 & pbVar2[lVar9] | bVar17 >> (8 - bVar13 & 0x1f);
      }
      uVar8 = (ulonglong)((int)uVar8 + 8);
      param_4 = param_4 + iVar14;
      uVar15 = uVar15 + iVar14;
      lVar10 = lVar9;
    } while (uVar8 < uVar1);
  }
  return CONCAT71((int7)(uVar8 >> 8),1);
}

