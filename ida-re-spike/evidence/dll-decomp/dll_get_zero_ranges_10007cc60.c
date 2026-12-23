// requested: get_zero_ranges
// resolved: get_zero_ranges @ 10007cc60


bool get_zero_ranges(longlong param_1,ulonglong *param_2)

{
  ulonglong *puVar1;
  ulonglong uVar2;
  ulonglong uVar3;
  longlong lStack_48;
  longlong lStack_40;
  undefined8 uStack_38;
  undefined8 uStack_30;
  undefined4 uStack_28;
  
                    /* 0x7cc60  847  get_zero_ranges */
  FUN_100064770(param_1,*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x3a8);
  *(undefined8 *)(param_1 + 0x18) = 0;
  if (param_2 != (ulonglong *)0x0) {
    lStack_48 = 0;
    lStack_40 = 0;
    uStack_38 = 0;
    uStack_30 = 0;
    uStack_28 = 0xffffffff;
    if (*param_2 < param_2[1]) {
      uVar2 = *param_2;
      uVar3 = param_2[1];
      lStack_48 = qvector_reserve(&lStack_48,0,1,0x10);
      puVar1 = (ulonglong *)(lStack_48 + lStack_40 * 0x10);
      *puVar1 = uVar2;
      puVar1[1] = uVar3;
      lStack_40 = lStack_40 + 1;
    }
    rangeset_t_intersect(param_1,&lStack_48);
    if (lStack_48 != 0) {
      lStack_40 = 0;
      func_0x0001003afc60();
    }
  }
  return *(longlong *)(param_1 + 8) != 0;
}

