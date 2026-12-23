// requested: get_stock_tinfo
// resolved: get_stock_tinfo @ 1000e1ce0


undefined8 get_stock_tinfo(undefined8 param_1,uint param_2)

{
  longlong lVar1;
  
                    /* 0xe1ce0  797  get_stock_tinfo */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x700);
  if (*(int *)(lVar1 + 0x40) == 0) {
    if (param_2 - 0x16 < 3) {
      FUN_1000d7380(lVar1,0x14);
    }
    if (param_2 < 0x1f) {
      FUN_1000d7380(lVar1,param_2);
      func_0x00010002e9f0(param_1,lVar1 + ((longlong)(int)param_2 + 0x14) * 8);
      return 1;
    }
  }
  return 0;
}

