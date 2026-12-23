// requested: eldexp
// resolved: eldexp @ 1003c8ee0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void eldexp(undefined2 *param_1,int param_2,undefined8 *param_3)

{
  char cVar1;
  ushort uVar2;
  undefined1 auStack_58 [32];
  undefined4 uStack_38;
  short sStack_28;
  ushort uStack_26;
  undefined2 uStack_24;
  undefined2 uStack_22;
  undefined2 uStack_20;
  undefined2 uStack_1e;
  undefined2 uStack_1c;
  undefined2 uStack_1a;
  undefined2 uStack_18;
  undefined2 uStack_16;
  undefined2 uStack_14;
  ulonglong uStack_10;
  
                    /* 0x3c8ee0  389  eldexp */
  uStack_10 = _DAT_101fb7140 ^ (ulonglong)auStack_58;
  uStack_38 = 0x70;
  sStack_28 = (short)param_1[7] >> 0xf;
  uStack_26 = param_1[7] & 0x7fff;
  uStack_24 = 0;
  uStack_22 = param_1[6];
  uStack_20 = param_1[5];
  uStack_1e = param_1[4];
  uStack_1c = param_1[3];
  uStack_1a = param_1[2];
  uStack_18 = param_1[1];
  uStack_16 = *param_1;
  uStack_14 = 0;
  cVar1 = emdnorm(&sStack_28,0,0,(uint)uStack_26 + param_2);
  if (cVar1 == '\0') {
    *param_3 = 0;
    param_3[1] = 0;
    FUN_1015efaf0(uStack_10 ^ (ulonglong)auStack_58);
    return;
  }
  uVar2 = uStack_26;
  if (sStack_28 != 0) {
    uVar2 = uStack_26 | 0x8000;
  }
  *(ushort *)((longlong)param_3 + 0xe) = uVar2;
  *(undefined2 *)((longlong)param_3 + 0xc) = uStack_22;
  *(undefined2 *)((longlong)param_3 + 10) = uStack_20;
  *(undefined2 *)(param_3 + 1) = uStack_1e;
  *(undefined2 *)((longlong)param_3 + 6) = uStack_1c;
  *(undefined2 *)((longlong)param_3 + 4) = uStack_1a;
  *(undefined2 *)((longlong)param_3 + 2) = uStack_18;
  *(undefined2 *)param_3 = uStack_16;
  FUN_1015efaf0(uStack_10 ^ (ulonglong)auStack_58);
  return;
}

