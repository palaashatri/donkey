// requested: get_first_fixup_ea
// resolved: get_first_fixup_ea @ 10009dc80


undefined8 get_first_fixup_ea(void)

{
                    /* 0x9dc80  614  get_first_fixup_ea */
  if (*(longlong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x7d8) == 0) {
    return 0xffffffffffffffff;
  }
  return *(undefined8 *)(**(longlong **)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 2000) + 0x20)
  ;
}

