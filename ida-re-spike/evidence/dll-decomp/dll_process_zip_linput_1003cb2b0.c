// requested: process_zip_linput
// resolved: process_zip_linput @ 1003cb2b0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void process_zip_linput(undefined8 param_1,undefined8 param_2,undefined8 param_3)

{
  int iVar1;
  int iVar2;
  ulonglong uVar3;
  undefined1 auStack_a8 [32];
  longlong alStack_88 [2];
  undefined *puStack_78;
  undefined *puStack_70;
  code *pcStack_68;
  undefined *puStack_60;
  code *pcStack_58;
  undefined *puStack_50;
  code *pcStack_48;
  undefined8 uStack_40;
  longlong *plStack_38;
  ulonglong auStack_30 [2];
  ulonglong uStack_20;
  
                    /* 0x3cb2b0  1323  process_zip_linput */
  uStack_20 = _DAT_101fb7140 ^ (ulonglong)auStack_a8;
  puStack_78 = &UNK_100088c50;
  puStack_70 = &UNK_1003cb120;
  pcStack_68 = FUN_1003cb1b0;
  puStack_60 = &UNK_1003cb1a0;
  pcStack_58 = FUN_1003cb140;
  puStack_50 = &is_control_tty;
  pcStack_48 = FUN_1003cb100;
  uStack_40 = param_1;
  alStack_88[0] = FUN_1016192a0(&UNK_10198f3cf,&puStack_78);
  if (alStack_88[0] != 0) {
    plStack_38 = alStack_88;
    iVar1 = func_0x000101618e00(alStack_88[0],auStack_30);
    if (auStack_30[0] != 0) {
      iVar2 = 1;
      do {
        if (((iVar1 != 0) || (iVar1 = FUN_1003cabf0(alStack_88[0],param_2,param_3), iVar1 != 0)) ||
           ((uVar3 = (ulonglong)iVar2, uVar3 < auStack_30[0] &&
            (iVar1 = FUN_101618ea0(alStack_88[0]), iVar1 != 0)))) break;
        iVar1 = 0;
        iVar2 = iVar2 + 1;
      } while (uVar3 < auStack_30[0]);
    }
    FUN_101618c90(alStack_88[0]);
  }
  FUN_1015efaf0(uStack_20 ^ (ulonglong)auStack_a8);
  return;
}

