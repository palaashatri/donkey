// requested: get_undo_state
// resolved: get_undo_state @ 10010ecd0


undefined4 get_undo_state(void)

{
  char cVar1;
  
                    /* 0x10ecd0  832  get_undo_state */
  cVar1 = func_0x00010009ef90();
  if (cVar1 == '\0') {
    return 0;
  }
  return *(undefined4 *)(*(longlong *)(lRam0000000101fddb40 + 0x718) + 0x74);
}

