// requested: dirtree_get_dir_size
// resolved: dirtree_get_dir_size @ 10033bc80


undefined8 dirtree_get_dir_size(longlong param_1,ulonglong param_2)

{
  longlong lVar1;
  
                    /* 0x33bc80  347  dirtree_get_dir_size */
  if ((param_2 == 0xffffffffffffffff) || (*(ulonglong *)(param_1 + 0x38) <= param_2)) {
    return 0xffffffffffffffff;
  }
  lVar1 = param_2 * 0xc0 + *(longlong *)(param_1 + 0x30);
  FUN_10033b2e0(param_1,param_2,lVar1,0);
  return *(undefined8 *)(lVar1 + 0x20);
}

