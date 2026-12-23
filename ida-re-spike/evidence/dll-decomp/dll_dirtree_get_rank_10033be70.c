// requested: dirtree_get_rank
// resolved: dirtree_get_rank @ 10033be70


longlong dirtree_get_rank(longlong param_1,ulonglong param_2,undefined8 param_3)

{
  longlong lVar1;
  longlong lVar2;
  
  if (*(ulonglong *)(param_1 + 0x38) <= param_2) {
    return -1;
  }
  lVar2 = param_2 * 0xc0 + *(longlong *)(param_1 + 0x30);
  lVar1 = FUN_1003365e0(lVar2,param_3);
  if (lVar1 == *(longlong *)(lVar2 + 0x20) +
               *(longlong *)(lVar2 + 0x18) + *(longlong *)(lVar2 + 0x20) * 8) {
    return -1;
  }
  return (lVar1 - *(longlong *)(lVar2 + 0x18)) / 9;
}

