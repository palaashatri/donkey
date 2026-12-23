// requested: bitrange_t_extract_using_bitrange
// resolved: bitrange_t_extract_using_bitrange @ 1003cc580


undefined8
bitrange_t_extract_using_bitrange
          (ushort *param_1,byte *param_2,longlong param_3,longlong param_4,longlong param_5,
          char param_6)

{
  ulonglong uVar1;
  ulonglong uVar2;
  ushort uVar3;
  int iVar4;
  longlong lVar5;
  byte *pbVar6;
  ulonglong uVar7;
  byte bVar8;
  longlong lVar9;
  longlong lVar10;
  ulonglong uVar11;
  ulonglong uVar12;
  byte bVar13;
  ulonglong uVar14;
  
                    /* 0x3cc580  98  bitrange_t_extract_using_bitrange */
  uVar7 = (ulonglong)param_1[1];
  uVar3 = *param_1;
  uVar12 = (ulonglong)uVar3;
  lVar9 = 1;
  uVar1 = param_5 * 8 - 8;
  uVar14 = param_5 * 8;
  if (param_1[1] != 0) {
    uVar14 = uVar7;
  }
  bVar8 = (byte)uVar3 & 7;
  uVar11 = (ulonglong)(uVar3 >> 3);
  uVar2 = uVar14 + uVar12;
  if (param_6 != '\0') {
    param_2 = param_2 + param_3 + -1;
    lVar9 = 0xffffffff;
    uVar11 = (param_5 - uVar11) - 1;
  }
  iVar4 = (int)lVar9;
  if (uVar12 < uVar2) {
    lVar10 = (longlong)iVar4;
    do {
      lVar5 = 0;
      if (uVar12 <= uVar1) {
        lVar5 = lVar10;
      }
      iVar4 = 0;
      if (uVar12 <= uVar1) {
        iVar4 = (int)lVar9;
      }
      lVar9 = (longlong)iVar4;
      pbVar6 = (byte *)((uVar11 & 0xffffffff) + param_4);
      bVar13 = *pbVar6 >> bVar8;
      if (((uVar3 & 7) != 0) && (iVar4 != 0)) {
        bVar13 = pbVar6[lVar5] << (8 - bVar8 & 0x1f) | bVar13;
      }
      uVar7 = 0;
      uVar12 = (ulonglong)((int)uVar12 + 8);
      *param_2 = bVar13;
      uVar11 = uVar11 + lVar9;
      param_2 = param_2 + lVar9;
      lVar10 = lVar5;
    } while (uVar12 < uVar2);
  }
  if ((uVar14 & 7) != 0) {
    uVar7 = (ulonglong)iVar4;
    param_2[-uVar7] = param_2[-uVar7] & ('\x01' << ((byte)uVar14 & 7)) - 1U;
  }
  return CONCAT71((int7)(uVar7 >> 8),1);
}

