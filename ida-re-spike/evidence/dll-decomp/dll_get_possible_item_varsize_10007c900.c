// requested: get_possible_item_varsize
// resolved: get_possible_item_varsize @ 10007c900


longlong get_possible_item_varsize(longlong param_1,undefined8 *param_2)

{
  int iVar1;
  longlong lVar2;
  longlong lVar3;
  undefined8 uStackX_18;
  undefined8 uStackX_20;
  
  lVar2 = get_tinfo_property(*param_2,0x11e);
  if (lVar2 != 0) {
    lVar2 = func_0x0001000e1ea0(0,*param_2,0);
    if (lVar2 - 1U < 0xfffffffffffffffe) {
      uStackX_18 = 0;
      copy_tinfo_t(&uStackX_18,param_2);
      iVar1 = FUN_10006f400(&uStackX_18);
      uStackX_20 = 0;
      if ((iVar1 != -1) && (param_1 != -1)) {
        lVar3 = get_udm_by_tid(&uStackX_20,0,param_1);
        if (lVar3 == -1) {
          lVar3 = get_max_strlit_length(lVar2 + param_1,iVar1,0);
          lVar2 = lVar2 + lVar3;
        }
      }
      clear_tinfo_t(&uStackX_20);
      return lVar2;
    }
  }
  return -1;
}

