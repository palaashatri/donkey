// requested: get_auto_state
// resolved: get_auto_state @ 1000f1b60


undefined4 get_auto_state(void)

{
                    /* 0xf1b60  534  get_auto_state */
  return *(undefined4 *)
          (*(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x5e0) + 0x70);
}

