// requested: emovo
// resolved: emovo @ 1003c94f0


void emovo(short *param_1,short *param_2)

{
  ushort uVar1;
  
                    /* 0x3c94f0  395  emovo */
  uVar1 = param_1[1] | 0x8000;
  if (*param_1 == 0) {
    uVar1 = param_1[1];
  }
  param_2[7] = uVar1;
  param_2[6] = param_1[3];
  param_2[5] = param_1[4];
  param_2[4] = param_1[5];
  param_2[3] = param_1[6];
  param_2[2] = param_1[7];
  param_2[1] = param_1[8];
  *param_2 = param_1[9];
  return;
}

