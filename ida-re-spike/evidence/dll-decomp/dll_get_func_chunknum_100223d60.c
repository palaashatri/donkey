// requested: get_func_chunknum
// resolved: get_func_chunknum @ 100223d60


int get_func_chunknum(ulonglong *param_1,ulonglong param_2)

{
  longlong lVar1;
  
                    /* 0x223d60  634  get_func_chunknum */
  if ((param_1 != (ulonglong *)0x0) && (param_2 != 0xffffffffffffffff)) {
    if ((*param_1 <= param_2) && (param_2 < param_1[1])) {
      return 0;
    }
    lVar1 = FUN_10021a110(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_1,param_2);
    if (lVar1 != 0) {
      return (int)((longlong)(lVar1 - param_1[0x11]) >> 4) + 1;
    }
  }
  return -1;
}

