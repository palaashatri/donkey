// requested: base64_encode
// resolved: base64_encode @ 101629340


ulonglong base64_encode(ulonglong *param_1,byte *param_2,ulonglong param_3)

{
  byte bVar1;
  undefined1 uVar2;
  ulonglong in_RAX;
  ulonglong uVar3;
  uint uVar4;
  ulonglong uVar5;
  ulonglong uVar6;
  longlong lVar7;
  longlong lVar8;
  int iVar9;
  int iVar10;
  uint uVar11;
  ulonglong uStackX_18;
  uint uStackX_20;
  
                    /* 0x1629340  87  base64_encode */
  if (((param_2 == (byte *)0x0) || (param_1 == (ulonglong *)0x0)) || ((longlong)param_3 < 0)) {
    return in_RAX & 0xffffffffffffff00;
  }
  iVar9 = 0;
  uVar11 = 0;
  if (param_3 % 3 == 0) {
    uStackX_20 = 0;
  }
  else {
    uStackX_20 = 3 - (int)(param_3 % 3);
  }
  uStackX_18 = param_3;
  if (param_3 != 0) {
    do {
      bVar1 = *param_2;
      iVar10 = iVar9 + 8;
      param_2 = param_2 + 1;
      uVar11 = uVar11 << 8 | (uint)bVar1;
      if (6 < iVar10) {
        lVar7 = (longlong)iVar10;
        uVar4 = (iVar9 + 1U) / 6 + 1;
        uVar5 = (ulonglong)uVar4;
        do {
          lVar7 = lVar7 + -6;
          uVar2 = (&UNK_101d66d60)[uVar11 >> ((byte)lVar7 & 0x3f) & 0x3f];
          lVar8 = param_1[1] - 1;
          if (param_1[1] == 0) {
            lVar8 = 0;
          }
          uVar6 = lVar8 + 2;
          if (param_1[2] < uVar6) {
            uVar3 = qvector_reserve(param_1,*param_1,uVar6,1);
            *param_1 = uVar3;
          }
          param_1[1] = uVar6;
          *(undefined1 *)(lVar8 + *param_1) = uVar2;
          *(undefined1 *)(*param_1 + 1 + lVar8) = 0;
          uVar5 = uVar5 - 1;
        } while (uVar5 != 0);
        iVar10 = iVar10 + uVar4 * -6;
      }
      iVar9 = iVar10;
      uStackX_18 = uStackX_18 - 1;
    } while (uStackX_18 != 0);
    if (iVar9 != 0) {
      FUN_10002e830(param_1,(&UNK_101d66d60)[uVar11 << (6U - (char)iVar9 & 0x1f) & 0x3f]);
    }
  }
  uVar5 = (ulonglong)uStackX_20;
  if (0 < (int)uStackX_20) {
    uVar6 = (ulonglong)uStackX_20;
    do {
      lVar7 = param_1[1] - 1;
      if (param_1[1] == 0) {
        lVar7 = 0;
      }
      uVar5 = lVar7 + 2;
      if (param_1[2] < uVar5) {
        uVar3 = qvector_reserve(param_1,*param_1,uVar5,1);
        *param_1 = uVar3;
      }
      param_1[1] = uVar5;
      *(undefined1 *)(lVar7 + *param_1) = 0x3d;
      uVar5 = *param_1;
      *(undefined1 *)(uVar5 + 1 + lVar7) = 0;
      uVar6 = uVar6 - 1;
    } while (uVar6 != 0);
  }
  return CONCAT71((int7)(uVar5 >> 8),1);
}

