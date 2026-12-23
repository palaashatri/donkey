// requested: 0x101607990
// resolved: FUN_101607990 @ 101607990


longlong FUN_101607990(longlong param_1)

{
  longlong lVar1;
  
  lVar1 = *(longlong *)(param_1 + 0xa68);
  if (*(longlong *)(lVar1 + 8) == 0) {
    FUN_101607920();
    lVar1 = *(longlong *)(param_1 + 0xa68);
  }
  return lVar1;
}

