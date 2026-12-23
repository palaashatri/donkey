// requested: aes_setkey_dec
// resolved: aes_setkey_dec @ 10193c900


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void aes_setkey_dec(int *param_1)

{
  longlong lVar1;
  int iVar2;
  uint uVar3;
  char cVar4;
  uint *puVar5;
  uint *puVar6;
  undefined1 auStack_158 [32];
  int aiStack_138 [2];
  longlong lStack_130;
  ulonglong uStack_18;
  
                    /* 0x193c900  38  aes_setkey_dec */
  uStack_18 = _DAT_101fb7140 ^ (ulonglong)auStack_158;
  *(int **)(param_1 + 2) = param_1 + 4;
  cVar4 = FUN_10193b8b0(aiStack_138);
  if (cVar4 != '\0') {
    *param_1 = aiStack_138[0];
    lVar1 = lStack_130 + (longlong)(aiStack_138[0] * 4) * 4;
    param_1[4] = *(int *)(lStack_130 + (longlong)(aiStack_138[0] * 4) * 4);
    puVar6 = (uint *)(lVar1 + -0x10);
    param_1[5] = *(int *)(lVar1 + 4);
    param_1[6] = *(int *)(lVar1 + 8);
    param_1[7] = *(int *)(lVar1 + 0xc);
    puVar5 = (uint *)(param_1 + 8);
    iVar2 = *param_1;
    while (iVar2 = iVar2 + -1, 0 < iVar2) {
      uVar3 = *puVar6;
      *puVar5 = *(uint *)(&UNK_101e26950 + (ulonglong)(byte)(&UNK_101e26750)[uVar3 & 0xff] * 4) ^
                *(uint *)(&UNK_101e27550 + (ulonglong)(byte)(&UNK_101e26750)[uVar3 >> 0x18] * 4) ^
                *(uint *)(&UNK_101e27150 +
                         (ulonglong)(byte)(&UNK_101e26750)[uVar3 >> 0x10 & 0xff] * 4) ^
                *(uint *)(&UNK_101e26d50 + (ulonglong)(byte)(&UNK_101e26750)[uVar3 >> 8 & 0xff] * 4)
      ;
      uVar3 = puVar6[1];
      puVar5[1] = *(uint *)(&UNK_101e26950 + (ulonglong)(byte)(&UNK_101e26750)[uVar3 & 0xff] * 4) ^
                  *(uint *)(&UNK_101e27550 + (ulonglong)(byte)(&UNK_101e26750)[uVar3 >> 0x18] * 4) ^
                  *(uint *)(&UNK_101e27150 +
                           (ulonglong)(byte)(&UNK_101e26750)[uVar3 >> 0x10 & 0xff] * 4) ^
                  *(uint *)(&UNK_101e26d50 +
                           (ulonglong)(byte)(&UNK_101e26750)[uVar3 >> 8 & 0xff] * 4);
      uVar3 = puVar6[2];
      puVar5[2] = *(uint *)(&UNK_101e26950 + (ulonglong)(byte)(&UNK_101e26750)[uVar3 & 0xff] * 4) ^
                  *(uint *)(&UNK_101e27550 + (ulonglong)(byte)(&UNK_101e26750)[uVar3 >> 0x18] * 4) ^
                  *(uint *)(&UNK_101e27150 +
                           (ulonglong)(byte)(&UNK_101e26750)[uVar3 >> 0x10 & 0xff] * 4) ^
                  *(uint *)(&UNK_101e26d50 +
                           (ulonglong)(byte)(&UNK_101e26750)[uVar3 >> 8 & 0xff] * 4);
      uVar3 = puVar6[3];
      puVar6 = puVar6 + -4;
      puVar5[3] = *(uint *)(&UNK_101e26950 + (ulonglong)(byte)(&UNK_101e26750)[uVar3 & 0xff] * 4) ^
                  *(uint *)(&UNK_101e27550 + (ulonglong)(byte)(&UNK_101e26750)[uVar3 >> 0x18] * 4) ^
                  *(uint *)(&UNK_101e27150 +
                           (ulonglong)(byte)(&UNK_101e26750)[uVar3 >> 0x10 & 0xff] * 4) ^
                  *(uint *)(&UNK_101e26d50 +
                           (ulonglong)(byte)(&UNK_101e26750)[uVar3 >> 8 & 0xff] * 4);
      puVar5 = puVar5 + 4;
    }
    *puVar5 = *puVar6;
    puVar5[1] = puVar6[1];
    puVar5[2] = puVar6[2];
    puVar5[3] = puVar6[3];
  }
  FUN_1015efaf0(uStack_18 ^ (ulonglong)auStack_158);
  return;
}

