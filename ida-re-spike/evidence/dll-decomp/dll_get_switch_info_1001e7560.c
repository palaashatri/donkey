// requested: get_switch_info
// resolved: get_switch_info @ 1001e7560


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void get_switch_info(uint *param_1,undefined8 param_2)

{
  longlong lVar1;
  longlong lVar2;
  uint uVar3;
  undefined1 auStack_458 [32];
  undefined8 uStack_438;
  undefined4 uStack_430;
  undefined8 auStack_428 [2];
  undefined1 auStack_418 [1024];
  ulonglong uStack_18;
  
                    /* 0x1e7560  809  get_switch_info */
  lVar1 = lRam0000000101fddb40;
  uStack_18 = _DAT_101fb7140 ^ (ulonglong)auStack_458;
  auStack_428[0] = ea2node(param_2);
  uStack_430 = 0x53;
  uStack_438 = 0x400;
  lVar2 = FUN_100363a30(auStack_428,lVar1,8,auStack_418);
  if ((0 < lVar2) && (param_1 != (uint *)0x0)) {
    FUN_1001e6330(param_1,auStack_418,lVar2);
    uVar3 = *param_1;
    if ((uVar3 & 1) == 0) {
      uVar3 = uVar3 & 0xfffeffff;
      *param_1 = uVar3;
    }
    if ((*(int *)(lVar1 + 900) == 0xd) && ((uVar3 & 0x84002) == 0x84002)) {
      *param_1 = uVar3 & 0xfff7bffd;
    }
    FUN_1001e3c50(lVar1,param_1,param_2);
  }
  FUN_1015efaf0(uStack_18 ^ (ulonglong)auStack_458);
  return;
}

