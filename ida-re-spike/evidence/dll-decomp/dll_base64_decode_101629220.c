// requested: base64_decode
// resolved: base64_decode @ 101629220


undefined8 base64_decode(longlong *param_1,byte *param_2,longlong param_3)

{
  uint uVar1;
  longlong lVar2;
  undefined8 uVar3;
  byte bVar4;
  int iVar5;
  ulonglong uVar6;
  uint uVar7;
  uint uVar8;
  
                    /* 0x1629220  86  base64_decode */
  if (((param_2 == (byte *)0x0) || (param_1 == (longlong *)0x0)) || (param_3 < 0)) {
code_r0x000101629315:
    uVar3 = 0;
  }
  else {
    uVar7 = 0;
    uVar1 = 0;
    while ((param_3 != 0 && (bVar4 = *param_2, bVar4 != 0x3d))) {
      param_2 = param_2 + 1;
      if ((int)*(uint *)(&UNK_101d66db0 + (ulonglong)bVar4 * 4) < 0) goto code_r0x000101629315;
      uVar8 = uVar1 + 6;
      uVar7 = uVar7 << 6 | *(uint *)(&UNK_101d66db0 + (ulonglong)bVar4 * 4);
      if (7 < (int)uVar8) {
        iVar5 = uVar1 - 2;
        uVar6 = (ulonglong)(uVar8 >> 3);
        uVar8 = uVar8 + (uVar8 >> 3) * -8;
        do {
          bVar4 = (byte)iVar5;
          if ((ulonglong)param_1[2] < param_1[1] + 1U) {
            lVar2 = qvector_reserve(param_1,*param_1,param_1[1] + 1U,1);
            *param_1 = lVar2;
          }
          iVar5 = iVar5 + -8;
          *(char *)(*param_1 + param_1[1]) = (char)(uVar7 >> (bVar4 & 0x1f));
          param_1[1] = param_1[1] + 1;
          uVar6 = uVar6 - 1;
        } while (uVar6 != 0);
      }
      param_3 = param_3 + -1;
      uVar1 = uVar8;
    }
    uVar3 = 1;
  }
  return uVar3;
}

