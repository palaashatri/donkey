// requested: del_items
// resolved: del_items @ 10007be30


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void del_items(undefined8 param_1,undefined4 param_2,undefined8 param_3,longlong param_4)

{
  undefined8 uVar1;
  longlong lVar2;
  undefined1 auStack_128 [32];
  undefined1 *puStack_108;
  undefined1 *puStack_f8;
  undefined1 auStack_f0 [56];
  undefined8 uStack_b8;
  undefined *puStack_a8;
  longlong lStack_a0;
  undefined **ppuStack_70;
  longlong alStack_68 [7];
  longlong *plStack_30;
  ulonglong uStack_28;
  
                    /* 0x7be30  290  del_items */
  lVar2 = lRam0000000101fddb40;
  uStack_28 = _DAT_101fb7140 ^ (ulonglong)auStack_128;
  plStack_30 = (longlong *)0x0;
  if (param_4 != 0) {
    puStack_a8 = &UNK_1019931a0;
    ppuStack_70 = &puStack_a8;
    lStack_a0 = param_4;
    FUN_1000652a0(&puStack_a8,alStack_68);
    if (ppuStack_70 != (undefined **)0x0) {
      (**(code **)(*ppuStack_70 + 0x20))(ppuStack_70,ppuStack_70 != &puStack_a8);
    }
  }
  uVar1 = *(undefined8 *)(lVar2 + 0x668);
  puStack_f8 = auStack_f0;
  uStack_b8 = 0;
  if (plStack_30 != (longlong *)0x0) {
    uStack_b8 = (**(code **)*plStack_30)(plStack_30,auStack_f0);
  }
  puStack_108 = auStack_f0;
  FUN_100069bf0(uVar1,param_1,param_2,param_3);
  if (plStack_30 != (longlong *)0x0) {
    (**(code **)(*plStack_30 + 0x20))(plStack_30,plStack_30 != alStack_68);
  }
  FUN_1015efaf0(uStack_28 ^ (ulonglong)auStack_128);
  return;
}

