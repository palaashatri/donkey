// requested: bf_decrypt_cbc
// resolved: bf_decrypt_cbc @ 10193d0b0


void bf_decrypt_cbc(longlong param_1,ulonglong *param_2,longlong param_3,undefined8 param_4,
                   ulonglong *param_5)

{
  ulonglong uVar1;
  byte bVar2;
  byte bVar3;
  byte bVar4;
  byte *pbVar5;
  longlong lVar6;
  byte bVar7;
  byte bVar8;
  byte bVar9;
  uint auStackX_18 [4];
  uint auStack_38 [4];
  
                    /* 0x193d0b0  91  bf_decrypt_cbc */
  if (param_3 != 0) {
    lVar6 = (param_3 - 1U >> 3) + 1;
    pbVar5 = (byte *)(param_1 + 2);
    do {
      uVar1 = *param_2;
      auStackX_18[0] =
           (((uint)(byte)(uVar1 >> 8) | ((uint)uVar1 & 0xff) << 8) << 8 |
           (uint)(byte)(uVar1 >> 0x10)) << 8 | (uint)(byte)(uVar1 >> 0x18);
      auStack_38[0] =
           (((uint)((uVar1 >> 0x20 & 0xff) << 8) | (uint)(byte)(uVar1 >> 0x28)) << 8 |
           (uint)(byte)(uVar1 >> 0x30)) << 8 | (uint)(byte)(uVar1 >> 0x38);
      FUN_10193cb80(auStackX_18,auStack_38,param_4);
      pbVar5[1] = (byte)auStackX_18[0];
      pbVar5[5] = (byte)auStack_38[0];
      param_2 = param_2 + 1;
      bVar4 = (byte)(auStack_38[0] >> 0x18);
      pbVar5[2] = bVar4;
      bVar3 = (byte)(auStack_38[0] >> 0x10);
      pbVar5[3] = bVar3;
      bVar2 = (byte)(auStack_38[0] >> 8);
      pbVar5[4] = bVar2;
      bVar9 = (byte)(auStackX_18[0] >> 0x18);
      pbVar5[-2] = bVar9;
      bVar8 = (byte)(auStackX_18[0] >> 0x10);
      pbVar5[-1] = bVar8;
      bVar7 = (byte)(auStackX_18[0] >> 8);
      *pbVar5 = bVar7;
      pbVar5[-2] = bVar9 ^ (byte)*param_5;
      pbVar5[-1] = bVar8 ^ *(byte *)((longlong)param_5 + 1);
      *pbVar5 = bVar7 ^ *(byte *)((longlong)param_5 + 2);
      pbVar5[1] = (byte)auStackX_18[0] ^ *(byte *)((longlong)param_5 + 3);
      pbVar5[2] = bVar4 ^ *(byte *)((longlong)param_5 + 4);
      pbVar5[3] = bVar3 ^ *(byte *)((longlong)param_5 + 5);
      pbVar5[4] = bVar2 ^ *(byte *)((longlong)param_5 + 6);
      pbVar5[5] = (byte)auStack_38[0] ^ *(byte *)((longlong)param_5 + 7);
      *param_5 = uVar1;
      lVar6 = lVar6 + -1;
      pbVar5 = pbVar5 + 8;
    } while (lVar6 != 0);
  }
  return;
}

