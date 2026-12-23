// requested: emovi
// resolved: emovi @ 1003c9480


void emovi(short *param_1,short *param_2)

{
  ushort uVar1;
  
                    /* 0x3c9480  394  emovi */
  *param_2 = param_1[7] >> 0xf;
  uVar1 = param_1[7];
  param_2[2] = 0;
  param_2[1] = uVar1 & 0x7fff;
  param_2[3] = param_1[6];
  param_2[4] = param_1[5];
  param_2[5] = param_1[4];
  param_2[6] = param_1[3];
  param_2[7] = param_1[2];
  param_2[8] = param_1[1];
  param_2[9] = *param_1;
  param_2[10] = 0;
  return;
}

