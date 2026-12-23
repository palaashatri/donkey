// requested: calc_switch_cases
// resolved: calc_switch_cases @ 1001480c0


bool calc_switch_cases(longlong param_1,undefined8 param_2,undefined8 param_3,undefined8 param_4)

{
  int iVar1;
  undefined *puStack_28;
  undefined8 uStack_20;
  undefined8 uStack_18;
  longlong lStack_10;
  
                    /* 0x1480c0  144  calc_switch_cases */
  puStack_28 = &UNK_10199cf90;
  uStack_20 = 0xffffffffffffffff;
  uStack_18 = param_2;
  lStack_10 = param_1;
  iVar1 = FUN_100144d50(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_3,param_4,&puStack_28,
                        param_1 == 0);
  return iVar1 != -1;
}

