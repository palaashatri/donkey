// requested: ediv
// resolved: ediv @ 1003c8cc0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void ediv(undefined2 *param_1,undefined2 *param_2,undefined8 *param_3)

{
  char cVar1;
  int iVar2;
  ushort uVar3;
  ushort uVar4;
  undefined1 auStack_78 [32];
  undefined4 uStack_58;
  short sStack_48;
  ushort uStack_46;
  undefined2 uStack_44;
  undefined2 uStack_42;
  undefined2 uStack_40;
  undefined2 uStack_3e;
  undefined2 uStack_3c;
  undefined2 uStack_3a;
  undefined2 uStack_38;
  undefined2 uStack_36;
  undefined2 uStack_34;
  short sStack_30;
  ushort uStack_2e;
  undefined2 uStack_2c;
  undefined2 uStack_2a;
  undefined2 uStack_28;
  undefined2 uStack_26;
  undefined2 uStack_24;
  undefined2 uStack_22;
  undefined2 uStack_20;
  undefined2 uStack_1e;
  undefined2 uStack_1c;
  ulonglong uStack_18;
  
                    /* 0x3c8cc0  385  ediv */
  uStack_18 = _DAT_101fb7140 ^ (ulonglong)auStack_78;
  uStack_44 = 0;
  sStack_48 = (short)param_1[7] >> 0xf;
  uVar4 = param_1[7] & 0x7fff;
  uStack_42 = param_1[6];
  uStack_40 = param_1[5];
  uStack_3e = param_1[4];
  uStack_3c = param_1[3];
  uStack_3a = param_1[2];
  uStack_38 = param_1[1];
  uStack_36 = *param_1;
  sStack_30 = (short)param_2[7] >> 0xf;
  uVar3 = param_2[7] & 0x7fff;
  uStack_2a = param_2[6];
  uStack_28 = param_2[5];
  uStack_26 = param_2[4];
  uStack_24 = param_2[3];
  uStack_22 = param_2[2];
  uStack_20 = param_2[1];
  uStack_1e = *param_2;
  uStack_34 = 0;
  uStack_2c = 0;
  uStack_1c = 0;
  *param_3 = 0;
  param_3[1] = 0;
  uStack_46 = uVar4;
  uStack_2e = uVar3;
  if ((uVar3 != 0) && (uVar4 != 0)) {
    iVar2 = FUN_1003c70f0(&sStack_30,&sStack_48);
    uStack_58 = 0x70;
    cVar1 = emdnorm(&sStack_48,iVar2 != 0,0,((uint)uVar4 - (uint)uVar3) + 0x3fff);
    if (cVar1 != '\0') {
      uVar3 = uStack_46;
      if (sStack_48 != sStack_30) {
        uVar3 = uStack_46 | 0x8000;
      }
      *(ushort *)((longlong)param_3 + 0xe) = uVar3;
      *(undefined2 *)((longlong)param_3 + 0xc) = uStack_42;
      *(undefined2 *)((longlong)param_3 + 10) = uStack_40;
      *(undefined2 *)(param_3 + 1) = uStack_3e;
      *(undefined2 *)((longlong)param_3 + 6) = uStack_3c;
      *(undefined2 *)((longlong)param_3 + 4) = uStack_3a;
      *(undefined2 *)((longlong)param_3 + 2) = uStack_38;
      *(undefined2 *)param_3 = uStack_36;
    }
  }
  FUN_1015efaf0(uStack_18 ^ (ulonglong)auStack_78);
  return;
}

