// requested: qstat
// resolved: qstat @ 1003b7630


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void qstat(undefined8 param_1,ulonglong *param_2)

{
  code *pcVar1;
  int iVar2;
  longlong lVar3;
  undefined1 auStack_b8 [32];
  undefined4 uStack_98;
  undefined4 uStack_90;
  undefined8 uStack_88;
  longlong lStack_78;
  ulonglong uStack_70;
  uint uStack_60;
  ushort uStack_5c;
  ushort uStack_5a;
  short sStack_58;
  short sStack_56;
  short sStack_54;
  uint uStack_50;
  ulonglong uStack_48;
  ulonglong uStack_40;
  ulonglong uStack_38;
  ulonglong uStack_30;
  ulonglong uStack_28;
  
                    /* 0x3b7630  1427  qstat */
  uStack_28 = _DAT_101fb7140 ^ (ulonglong)auStack_b8;
  FUN_1003b6d70(&lStack_78,param_1);
  if (((1 < uStack_70) && (iVar2 = _wstat64(lStack_78,&uStack_60), iVar2 == 0)) &&
     (param_2 != (ulonglong *)0x0)) {
    if (uStack_70 < 2) {
      if (under_debugger == '\0') {
        interr(0x5ac);
        pcVar1 = (code *)swi(3);
        (*pcVar1)();
        return;
      }
      pcVar1 = (code *)swi(3);
      (*pcVar1)();
      return;
    }
    uStack_88 = 0;
    uStack_90 = 0x80;
    uStack_98 = 3;
    lVar3 = CreateFileW(lStack_78,0,7,0);
    if (lVar3 != -1) {
      FUN_1003b6ec0(&uStack_60,lVar3);
      CloseHandle(lVar3);
    }
    *param_2 = (ulonglong)uStack_60;
    *(uint *)(param_2 + 1) = (uint)uStack_5c;
    *(uint *)((longlong)param_2 + 0xc) = (uint)uStack_5a;
    *(int *)(param_2 + 2) = (int)sStack_58;
    *(int *)((longlong)param_2 + 0x14) = (int)sStack_56;
    *(int *)(param_2 + 3) = (int)sStack_54;
    param_2[4] = (ulonglong)uStack_50;
    param_2[5] = uStack_48;
    param_2[6] = 0;
    param_2[7] = uStack_40;
    param_2[8] = uStack_38;
    param_2[9] = uStack_30;
  }
  if (lStack_78 != 0) {
    uStack_70 = 0;
    qfree();
  }
  FUN_1015efaf0(uStack_28 ^ (ulonglong)auStack_b8);
  return;
}

