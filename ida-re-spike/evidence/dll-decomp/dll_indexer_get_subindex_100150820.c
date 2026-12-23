// requested: indexer_get_subindex
// resolved: indexer_get_subindex @ 100150820


undefined8 indexer_get_subindex(undefined8 param_1)

{
  longlong *plVar1;
  undefined8 uStackX_8;
  longlong alStackX_10 [3];
  
                    /* 0x150820  940  indexer_get_subindex */
  plVar1 = *(longlong **)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x738);
  if (*(char *)(*(longlong *)(*plVar1 + 0x668) + 0x201) != '\0') {
    uStackX_8 = param_1;
    func_0x000100139e50(plVar1 + 5,alStackX_10,&uStackX_8);
    if (alStackX_10[0] != plVar1[6]) {
      return *(undefined8 *)(alStackX_10[0] + 0x18);
    }
  }
  return 0;
}

