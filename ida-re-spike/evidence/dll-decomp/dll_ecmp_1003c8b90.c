// requested: ecmp
// resolved: ecmp @ 1003c8b90


int ecmp(undefined2 *param_1,undefined2 *param_2)

{
  ushort uVar1;
  longlong lVar2;
  int iVar3;
  int iVar4;
  ushort auStack_38 [4];
  undefined2 uStack_30;
  undefined2 uStack_2e;
  undefined2 uStack_2c;
  undefined2 uStack_2a;
  undefined2 uStack_28;
  undefined2 uStack_26;
  undefined2 uStack_24;
  ushort auStack_20 [4];
  undefined2 uStack_18;
  undefined2 uStack_16;
  undefined2 uStack_14;
  undefined2 uStack_12;
  undefined2 uStack_10;
  undefined2 uStack_e;
  undefined2 uStack_c;
  
                    /* 0x3c8b90  384  ecmp */
  uVar1 = param_1[7];
  auStack_38[3] = param_1[6];
  uStack_30 = param_1[5];
  uStack_2e = param_1[4];
  uStack_2c = param_1[3];
  uStack_2a = param_1[2];
  uStack_28 = param_1[1];
  uStack_26 = *param_1;
  auStack_38[1] = uVar1 & 0x7fff;
  auStack_20[0] = (short)param_2[7] >> 0xf;
  auStack_20[1] = param_2[7] & 0x7fff;
  lVar2 = 0;
  auStack_20[3] = param_2[6];
  uStack_18 = param_2[5];
  uStack_16 = param_2[4];
  uStack_14 = param_2[3];
  uStack_12 = param_2[2];
  uStack_10 = param_2[1];
  uStack_e = *param_2;
  auStack_38[0] = (short)uVar1 >> 0xf;
  auStack_38[2] = 0;
  uStack_24 = 0;
  auStack_20[2] = 0;
  uStack_c = 0;
  if ((short)uVar1 >> 0xf != auStack_20[0]) {
    iVar4 = 1;
    if ((short)uVar1 < 0) {
      iVar4 = -1;
    }
    return iVar4;
  }
  iVar4 = 1;
  if ((short)uVar1 < 0) {
    iVar4 = -1;
  }
  iVar3 = 10;
  do {
    if (*(ushort *)((longlong)auStack_38 + lVar2) != *(ushort *)((longlong)auStack_20 + lVar2)) {
      if (*(ushort *)((longlong)auStack_38 + lVar2) <= *(ushort *)((longlong)auStack_20 + lVar2)) {
        iVar4 = -iVar4;
      }
      return iVar4;
    }
    lVar2 = lVar2 + 2;
    iVar3 = iVar3 + -1;
  } while (iVar3 != 0);
  return 0;
}

