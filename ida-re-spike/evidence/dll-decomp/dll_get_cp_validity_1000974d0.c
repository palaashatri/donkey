// requested: get_cp_validity
// resolved: get_cp_validity @ 1000974d0


undefined1 get_cp_validity(undefined4 param_1,uint param_2,uint param_3)

{
  longlong lVar1;
  longlong lVar2;
  
                    /* 0x974d0  547  get_cp_validity */
  if (param_3 == 0xffffffff) {
    param_3 = param_2 + 1;
  }
  lVar1 = FUN_1001d24a0(uRam0000000101fddb40,param_1);
  while( true ) {
    if (param_3 <= param_2) {
      return 1;
    }
    if ((*(longlong *)(lVar1 + 0x38) == 0) ||
       (lVar2 = rangeset_t_find_range(lVar1 + 0x30,param_2), lVar2 == 0)) break;
    param_2 = param_2 + 1;
  }
  return 0;
}

