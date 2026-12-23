// requested: aes_decrypt_cbc
// resolved: aes_decrypt_cbc @ 10193c820


void aes_decrypt_cbc(uint *param_1,uint *param_2,longlong param_3,undefined8 param_4,uint *param_5)

{
  uint uVar1;
  uint uVar2;
  uint uVar3;
  uint *puVar4;
  longlong lVar5;
  longlong lVar6;
  longlong lVar7;
  uint uVar8;
  uint uVar9;
  uint uVar10;
  uint uVar11;
  
                    /* 0x193c820  37  aes_decrypt_cbc */
  if (param_3 != 0) {
    lVar6 = (longlong)param_5 - (longlong)param_1;
    lVar7 = (param_3 - 1U >> 4) + 1;
    do {
      uVar8 = *param_2;
      uVar9 = param_2[1];
      uVar10 = param_2[2];
      uVar11 = param_2[3];
      FUN_10193b240(param_1,param_2,param_4);
      if (((uint *)((longlong)param_5 + 0xfU) < param_1) ||
         ((uint *)((longlong)param_1 + 0xfU) < param_5)) {
        uVar1 = param_5[1];
        uVar2 = param_5[2];
        uVar3 = param_5[3];
        *param_1 = *param_1 ^ *param_5;
        param_1[1] = param_1[1] ^ uVar1;
        param_1[2] = param_1[2] ^ uVar2;
        param_1[3] = param_1[3] ^ uVar3;
      }
      else {
        lVar5 = 0x10;
        puVar4 = param_1;
        do {
          *(byte *)puVar4 = (byte)*puVar4 ^ *(byte *)(lVar6 + (longlong)puVar4);
          puVar4 = (uint *)((longlong)puVar4 + 1);
          lVar5 = lVar5 + -1;
        } while (lVar5 != 0);
      }
      param_1 = param_1 + 4;
      param_2 = param_2 + 4;
      lVar6 = lVar6 + -0x10;
      *param_5 = uVar8;
      param_5[1] = uVar9;
      param_5[2] = uVar10;
      param_5[3] = uVar11;
      lVar7 = lVar7 + -1;
    } while (lVar7 != 0);
  }
  return;
}

