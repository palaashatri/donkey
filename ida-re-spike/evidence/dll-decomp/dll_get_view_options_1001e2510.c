// requested: get_view_options
// resolved: get_view_options @ 1001e2510


longlong get_view_options(char param_1)

{
  char cVar1;
  longlong lVar2;
  
                    /* 0x1e2510  840  get_view_options */
  cVar1 = netnode_inited();
  if (cVar1 == '\0') {
    lVar2 = 0x101fde088;
    if (param_1 == '\0') {
      lVar2 = 0x101fde078;
    }
    return lVar2;
  }
  lVar2 = *(longlong *)(lRam0000000101fddb40 + 0x668) + 0x1a0;
  if (param_1 == '\0') {
    lVar2 = *(longlong *)(lRam0000000101fddb40 + 0x668) + 400;
  }
  return lVar2;
}

