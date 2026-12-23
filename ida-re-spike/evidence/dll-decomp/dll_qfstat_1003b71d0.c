// requested: qfstat
// resolved: qfstat @ 1003b71d0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void qfstat(ulonglong param_1,ulonglong *param_2)

{
  int iVar1;
  undefined8 uVar2;
  undefined1 auStack_68 [32];
  uint uStack_48;
  ushort uStack_44;
  ushort uStack_42;
  short sStack_40;
  short sStack_3e;
  short sStack_3c;
  uint uStack_38;
  ulonglong uStack_30;
  ulonglong uStack_28;
  ulonglong uStack_20;
  ulonglong uStack_18;
  ulonglong uStack_10;
  
                    /* 0x3b71d0  1371  qfstat */
  uStack_10 = _DAT_101fb7140 ^ (ulonglong)auStack_68;
  iVar1 = _fstat64(param_1,&uStack_48);
  if ((iVar1 == 0) && (param_2 != (ulonglong *)0x0)) {
    uVar2 = _get_osfhandle(param_1 & 0xffffffff);
    FUN_1003b6ec0(&uStack_48,uVar2);
    *(uint *)(param_2 + 1) = (uint)uStack_44;
    *(uint *)((longlong)param_2 + 0xc) = (uint)uStack_42;
    *(int *)(param_2 + 2) = (int)sStack_40;
    *(int *)((longlong)param_2 + 0x14) = (int)sStack_3e;
    *(int *)(param_2 + 3) = (int)sStack_3c;
    param_2[4] = (ulonglong)uStack_38;
    param_2[5] = uStack_30;
    param_2[6] = 0;
    param_2[7] = uStack_28;
    param_2[8] = uStack_20;
    param_2[9] = uStack_18;
    *param_2 = (ulonglong)uStack_48;
  }
  FUN_1015efaf0(uStack_10 ^ (ulonglong)auStack_68);
  return;
}

