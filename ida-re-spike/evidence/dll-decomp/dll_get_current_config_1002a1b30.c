// requested: get_current_config
// resolved: get_current_config @ 1002a1b30


longlong get_current_config(void)

{
  char cVar1;
  
                    /* 0x2a1b30  548  get_current_config */
  cVar1 = netnode_inited();
  if (cVar1 == '\0') {
    return 0x101fddf10;
  }
  return *(longlong *)(lRam0000000101fddb40 + 0x668) + 0x28;
}

