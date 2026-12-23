// requested: r50_to_asc
// resolved: r50_to_asc @ 1000aaa50


int r50_to_asc(undefined1 *param_1,ushort *param_2,int param_3)

{
  ushort uVar1;
  ulonglong uVar2;
  uint uVar3;
  
                    /* 0xaaa50  1472  r50_to_asc */
  if (param_3 < 1) {
    *param_1 = 0;
    return param_3;
  }
  do {
    uVar1 = *param_2;
    param_2 = param_2 + 1;
    if (63999 < uVar1) break;
    param_3 = param_3 + -1;
    uVar2 = (ulonglong)(uint)uVar1 / 0x640;
    *param_1 = (&UNK_101995658)[uVar2];
    uVar3 = (uint)uVar1 + (int)uVar2 * -0x640 & 0xffff;
    param_1[1] = (&UNK_101995658)[(ulonglong)uVar3 / 0x28];
    param_1[2] = (&UNK_101995658)[(int)(uVar3 % 0x28)];
    param_1 = param_1 + 3;
  } while (0 < param_3);
  *param_1 = 0;
  return param_3;
}

