// requested: calc_crc32
// resolved: calc_crc32 @ 1003cbcb0


uint calc_crc32(uint param_1,uint *param_2,uint param_3)

{
  byte *pbVar1;
  byte *pbVar2;
  uint uVar3;
  uint uVar4;
  ulonglong uVar5;
  uint uVar6;
  uint uVar7;
  uint uVar8;
  ulonglong uVar9;
  
                    /* 0x3cbcb0  124  calc_crc32 */
  uVar5 = (ulonglong)param_3;
  if (param_2 == (uint *)0x0) {
    return 0;
  }
  param_1 = ~param_1;
  if (0x16 < uVar5) {
    do {
      if (((ulonglong)param_2 & 3) == 0) break;
      uVar6 = *param_2;
      param_2 = (uint *)((longlong)param_2 + 1);
      param_1 = param_1 >> 8 ^
                *(uint *)(&UNK_101d632a0 + (ulonglong)(((byte)uVar6 ^ param_1) & 0xff) * 4);
      uVar5 = uVar5 - 1;
    } while (uVar5 != 0);
    uVar8 = 0;
    uVar6 = 0;
    uVar7 = 0;
    uVar4 = 0;
    uVar9 = uVar5 / 0x14;
    uVar5 = uVar5 % 0x14;
    while (uVar9 = uVar9 - 1, uVar9 != 0) {
      uVar4 = uVar4 ^ param_2[4];
      uVar8 = uVar8 ^ param_2[1];
      uVar6 = uVar6 ^ param_2[2];
      uVar7 = uVar7 ^ param_2[3];
      param_1 = param_1 ^ *param_2;
      param_2 = param_2 + 5;
      param_1 = *(uint *)(&UNK_101d636a0 + (ulonglong)(param_1 & 0xff) * 4) ^
                *(uint *)(&UNK_101d63ea0 + (ulonglong)(byte)(param_1 >> 0x10) * 4) ^
                *(uint *)(&UNK_101d63aa0 + (ulonglong)(byte)(param_1 >> 8) * 4) ^
                *(uint *)(&UNK_101d642a0 + (ulonglong)(param_1 >> 0x18) * 4);
      uVar8 = *(uint *)(&UNK_101d636a0 + (ulonglong)(uVar8 & 0xff) * 4) ^
              *(uint *)(&UNK_101d63ea0 + (ulonglong)(byte)(uVar8 >> 0x10) * 4) ^
              *(uint *)(&UNK_101d63aa0 + (ulonglong)(byte)(uVar8 >> 8) * 4) ^
              *(uint *)(&UNK_101d642a0 + (ulonglong)(uVar8 >> 0x18) * 4);
      uVar6 = *(uint *)(&UNK_101d636a0 + (ulonglong)(uVar6 & 0xff) * 4) ^
              *(uint *)(&UNK_101d63ea0 + (ulonglong)(byte)(uVar6 >> 0x10) * 4) ^
              *(uint *)(&UNK_101d63aa0 + (ulonglong)(byte)(uVar6 >> 8) * 4) ^
              *(uint *)(&UNK_101d642a0 + (ulonglong)(uVar6 >> 0x18) * 4);
      uVar7 = *(uint *)(&UNK_101d636a0 + (ulonglong)(uVar7 & 0xff) * 4) ^
              *(uint *)(&UNK_101d63ea0 + (ulonglong)(byte)(uVar7 >> 0x10) * 4) ^
              *(uint *)(&UNK_101d63aa0 + (ulonglong)(byte)(uVar7 >> 8) * 4) ^
              *(uint *)(&UNK_101d642a0 + (ulonglong)(uVar7 >> 0x18) * 4);
      uVar4 = *(uint *)(&UNK_101d636a0 + (ulonglong)(uVar4 & 0xff) * 4) ^
              *(uint *)(&UNK_101d63ea0 + (ulonglong)(byte)(uVar4 >> 0x10) * 4) ^
              *(uint *)(&UNK_101d63aa0 + (ulonglong)(byte)(uVar4 >> 8) * 4) ^
              *(uint *)(&UNK_101d642a0 + (ulonglong)(uVar4 >> 0x18) * 4);
    }
    uVar3 = (param_1 ^ *param_2) >> 8 ^
            *(uint *)(&UNK_101d632a0 + (ulonglong)((param_1 ^ *param_2) & 0xff) * 4);
    uVar3 = uVar3 >> 8 ^ *(uint *)(&UNK_101d632a0 + (ulonglong)(uVar3 & 0xff) * 4);
    uVar3 = uVar3 >> 8 ^ *(uint *)(&UNK_101d632a0 + (ulonglong)(uVar3 & 0xff) * 4);
    uVar8 = uVar3 >> 8 ^ *(uint *)(&UNK_101d632a0 + (ulonglong)(uVar3 & 0xff) * 4) ^ param_2[1] ^
            uVar8;
    uVar8 = uVar8 >> 8 ^ *(uint *)(&UNK_101d632a0 + (ulonglong)(uVar8 & 0xff) * 4);
    uVar8 = uVar8 >> 8 ^ *(uint *)(&UNK_101d632a0 + (ulonglong)(uVar8 & 0xff) * 4);
    uVar8 = uVar8 >> 8 ^ *(uint *)(&UNK_101d632a0 + (ulonglong)(uVar8 & 0xff) * 4);
    uVar6 = uVar8 >> 8 ^ *(uint *)(&UNK_101d632a0 + (ulonglong)(uVar8 & 0xff) * 4) ^ param_2[2] ^
            uVar6;
    uVar6 = uVar6 >> 8 ^ *(uint *)(&UNK_101d632a0 + (ulonglong)(uVar6 & 0xff) * 4);
    uVar6 = uVar6 >> 8 ^ *(uint *)(&UNK_101d632a0 + (ulonglong)(uVar6 & 0xff) * 4);
    uVar6 = uVar6 >> 8 ^ *(uint *)(&UNK_101d632a0 + (ulonglong)(uVar6 & 0xff) * 4);
    uVar7 = uVar6 >> 8 ^ *(uint *)(&UNK_101d632a0 + (ulonglong)(uVar6 & 0xff) * 4) ^ param_2[3] ^
            uVar7;
    uVar6 = uVar7 >> 8 ^ *(uint *)(&UNK_101d632a0 + (ulonglong)(uVar7 & 0xff) * 4);
    uVar6 = uVar6 >> 8 ^ *(uint *)(&UNK_101d632a0 + (ulonglong)(uVar6 & 0xff) * 4);
    uVar6 = uVar6 >> 8 ^ *(uint *)(&UNK_101d632a0 + (ulonglong)(uVar6 & 0xff) * 4);
    uVar4 = uVar6 >> 8 ^ *(uint *)(&UNK_101d632a0 + (ulonglong)(uVar6 & 0xff) * 4) ^ param_2[4] ^
            uVar4;
    uVar6 = uVar4 >> 8 ^ *(uint *)(&UNK_101d632a0 + (ulonglong)(uVar4 & 0xff) * 4);
    uVar6 = uVar6 >> 8 ^ *(uint *)(&UNK_101d632a0 + (ulonglong)(uVar6 & 0xff) * 4);
    uVar6 = uVar6 >> 8 ^ *(uint *)(&UNK_101d632a0 + (ulonglong)(uVar6 & 0xff) * 4);
    param_1 = uVar6 >> 8 ^ *(uint *)(&UNK_101d632a0 + (ulonglong)(uVar6 & 0xff) * 4);
    param_2 = param_2 + 5;
  }
  if (7 < uVar5) {
    uVar9 = uVar5 >> 3;
    uVar5 = uVar5 + uVar9 * -8;
    do {
      uVar6 = param_1 >> 8 ^
              *(uint *)(&UNK_101d632a0 + (ulonglong)(((byte)*param_2 ^ param_1) & 0xff) * 4);
      uVar6 = uVar6 >> 8 ^
              *(uint *)(&UNK_101d632a0 +
                       (ulonglong)((*(byte *)((longlong)param_2 + 1) ^ uVar6) & 0xff) * 4);
      uVar6 = uVar6 >> 8 ^
              *(uint *)(&UNK_101d632a0 +
                       (ulonglong)((*(byte *)((longlong)param_2 + 2) ^ uVar6) & 0xff) * 4);
      uVar6 = uVar6 >> 8 ^
              *(uint *)(&UNK_101d632a0 +
                       (ulonglong)((*(byte *)((longlong)param_2 + 3) ^ uVar6) & 0xff) * 4);
      uVar6 = uVar6 >> 8 ^
              *(uint *)(&UNK_101d632a0 + (ulonglong)(((byte)param_2[1] ^ uVar6) & 0xff) * 4);
      pbVar1 = (byte *)((longlong)param_2 + 6);
      uVar6 = uVar6 >> 8 ^
              *(uint *)(&UNK_101d632a0 +
                       (ulonglong)((*(byte *)((longlong)param_2 + 5) ^ uVar6) & 0xff) * 4);
      pbVar2 = (byte *)((longlong)param_2 + 7);
      param_2 = param_2 + 2;
      uVar6 = uVar6 >> 8 ^ *(uint *)(&UNK_101d632a0 + (ulonglong)((*pbVar1 ^ uVar6) & 0xff) * 4);
      param_1 = uVar6 >> 8 ^ *(uint *)(&UNK_101d632a0 + (ulonglong)((*pbVar2 ^ uVar6) & 0xff) * 4);
      uVar9 = uVar9 - 1;
    } while (uVar9 != 0);
  }
  for (; uVar5 != 0; uVar5 = uVar5 - 1) {
    uVar6 = *param_2;
    param_2 = (uint *)((longlong)param_2 + 1);
    param_1 = param_1 >> 8 ^
              *(uint *)(&UNK_101d632a0 + (ulonglong)(((byte)uVar6 ^ param_1) & 0xff) * 4);
  }
  return ~param_1;
}

