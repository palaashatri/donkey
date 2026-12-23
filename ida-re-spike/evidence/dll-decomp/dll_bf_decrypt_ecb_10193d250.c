// requested: bf_decrypt_ecb
// resolved: bf_decrypt_ecb @ 10193d250


void bf_decrypt_ecb(undefined1 *param_1,undefined1 *param_2)

{
  undefined4 auStackX_8 [2];
  undefined4 auStackX_10 [6];
  
                    /* 0x193d250  92  bf_decrypt_ecb */
  auStackX_8[0] = CONCAT31(CONCAT21(CONCAT11(*param_2,param_2[1]),param_2[2]),param_2[3]);
  auStackX_10[0] = CONCAT31(CONCAT21(CONCAT11(param_2[4],param_2[5]),param_2[6]),param_2[7]);
  FUN_10193cb80(auStackX_8,auStackX_10);
  *param_1 = (char)((uint)auStackX_8[0] >> 0x18);
  param_1[1] = (char)((uint)auStackX_8[0] >> 0x10);
  param_1[2] = (char)((uint)auStackX_8[0] >> 8);
  param_1[4] = (char)((uint)auStackX_10[0] >> 0x18);
  param_1[5] = (char)((uint)auStackX_10[0] >> 0x10);
  param_1[6] = (char)((uint)auStackX_10[0] >> 8);
  param_1[3] = (char)auStackX_8[0];
  param_1[7] = (char)auStackX_10[0];
  return;
}

