// requested: get_stkarg_area_info
// resolved: get_stkarg_area_info @ 10028f0f0


bool get_stkarg_area_info(undefined8 param_1,uint param_2)

{
  undefined1 uVar1;
  longlong lVar2;
  longlong *plVar3;
  
                    /* 0x28f0f0  796  get_stkarg_area_info */
  if (param_2 < 0x11) {
    param_2 = getinf(99);
  }
  if ((param_2 < 0x200) && ((0xff < param_2 || ((param_2 & 0xffffff0f) == 0)))) {
    lVar2 = FUN_10004bce0(0x7e4,param_1,param_2);
    return 0 < lVar2;
  }
  plVar3 = (longlong *)get_custom_callcnv(param_2);
  if (plVar3 == (longlong *)0x0) {
    return false;
  }
                    /* WARNING: Could not recover jumptable at 0x00010028f15b. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  uVar1 = (**(code **)(*plVar3 + 0x30))(plVar3,param_1);
  return (bool)uVar1;
}

