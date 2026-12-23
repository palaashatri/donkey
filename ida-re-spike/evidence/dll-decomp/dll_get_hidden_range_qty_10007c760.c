// requested: get_hidden_range_qty
// resolved: get_hidden_range_qty @ 10007c760


undefined4 get_hidden_range_qty(void)

{
  longlong lVar1;
  
                    /* 0x7c760  645  get_hidden_range_qty */
  lVar1 = *(longlong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x4b8);
  if (lVar1 == 0) {
    return 0;
  }
  return *(undefined4 *)(lVar1 + 8);
}

