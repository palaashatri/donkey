// requested: sha256_final
// resolved: sha256_final @ 1003d0290


void sha256_final(undefined1 *param_1,uint *param_2)

{
  uint uVar1;
  uint *puVar2;
  sbyte sVar3;
  ulonglong uVar4;
  uint uVar5;
  uint uVar6;
  
                    /* 0x3d0290  1712  sha256_final */
  uVar6 = *param_2 & 0x3f;
  uVar5 = uVar6 + 3 >> 2;
  if (uVar5 != 0) {
    puVar2 = param_2 + (ulonglong)uVar5 + 10;
    do {
      uVar1 = puVar2[-1];
      puVar2 = puVar2 + -1;
      *puVar2 = uVar1 >> 0x18 | (uVar1 & 0xff0000) >> 8 | (uVar1 & 0xff00) << 8 | uVar1 << 0x18;
      uVar5 = uVar5 - 1;
    } while (uVar5 != 0);
  }
  sVar3 = (sbyte)((~uVar6 & 3) << 3);
  param_2[(ulonglong)(uVar6 >> 2) + 10] =
       -0x80 << sVar3 & param_2[(ulonglong)(uVar6 >> 2) + 10] | 0x80 << sVar3;
  if (uVar6 < 0x38) {
    uVar5 = (uVar6 >> 2) + 1;
    uVar4 = (ulonglong)uVar5;
    if (0xd < uVar5) goto code_r0x0001003d034a;
  }
  else {
    uVar4 = 0;
    if (uVar6 < 0x3c) {
      param_2[0x19] = 0;
    }
    FUN_1003cf670(param_2);
  }
  func_0x0001015f0dcc(param_2 + uVar4 + 10,0,(ulonglong)(0xe - (int)uVar4) << 2);
code_r0x0001003d034a:
  param_2[0x18] = param_2[1] << 3 | *param_2 >> 0x1d;
  param_2[0x19] = *param_2 * 8;
  FUN_1003cf670(param_2);
  *param_1 = *(undefined1 *)((longlong)param_2 + 0xb);
  param_1[1] = *(undefined1 *)((longlong)param_2 + 10);
  param_1[2] = (char)(param_2[2] >> 8);
  param_1[3] = (char)param_2[2];
  param_1[4] = *(undefined1 *)((longlong)param_2 + 0xf);
  param_1[5] = *(undefined1 *)((longlong)param_2 + 0xe);
  param_1[6] = (char)(param_2[3] >> 8);
  param_1[7] = (char)param_2[3];
  param_1[8] = *(undefined1 *)((longlong)param_2 + 0x13);
  param_1[9] = *(undefined1 *)((longlong)param_2 + 0x12);
  param_1[10] = (char)(param_2[4] >> 8);
  param_1[0xb] = (char)param_2[4];
  param_1[0xc] = *(undefined1 *)((longlong)param_2 + 0x17);
  param_1[0xd] = *(undefined1 *)((longlong)param_2 + 0x16);
  param_1[0xe] = (char)(param_2[5] >> 8);
  param_1[0xf] = (char)param_2[5];
  param_1[0x10] = *(undefined1 *)((longlong)param_2 + 0x1b);
  param_1[0x11] = *(undefined1 *)((longlong)param_2 + 0x1a);
  param_1[0x12] = (char)(param_2[6] >> 8);
  param_1[0x13] = (char)param_2[6];
  param_1[0x14] = *(undefined1 *)((longlong)param_2 + 0x1f);
  param_1[0x15] = *(undefined1 *)((longlong)param_2 + 0x1e);
  param_1[0x16] = (char)(param_2[7] >> 8);
  param_1[0x17] = (char)param_2[7];
  param_1[0x18] = *(undefined1 *)((longlong)param_2 + 0x23);
  param_1[0x19] = *(undefined1 *)((longlong)param_2 + 0x22);
  param_1[0x1a] = (char)(param_2[8] >> 8);
  param_1[0x1b] = (char)param_2[8];
  param_1[0x1c] = *(undefined1 *)((longlong)param_2 + 0x27);
  param_1[0x1d] = *(undefined1 *)((longlong)param_2 + 0x26);
  param_1[0x1e] = (char)(param_2[9] >> 8);
  param_1[0x1f] = (char)param_2[9];
  return;
}

