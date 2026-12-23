// requested: indexer_register_subindex
// resolved: indexer_register_subindex @ 100150ae0


longlong indexer_register_subindex(longlong param_1)

{
  longlong lVar1;
  undefined8 *puVar2;
  longlong *plVar3;
  longlong lStackX_10;
  longlong lStackX_18;
  undefined1 auStack_18 [16];
  
                    /* 0x150ae0  945  indexer_register_subindex */
  plVar3 = *(longlong **)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x738);
  if ((*(char *)(*(longlong *)(*plVar3 + 0x668) + 0x201) == '\0') || (param_1 == 0)) {
    return 0;
  }
  lVar1 = plVar3[2];
  if (lVar1 == 0) {
    lStackX_10 = plVar3[4];
    plVar3[4] = lStackX_10 + 1;
  }
  else {
    lStackX_10 = *(longlong *)(plVar3[1] + -8 + lVar1 * 8);
    plVar3[2] = lVar1 + -1;
  }
  lStackX_18 = param_1;
  plVar3 = (longlong *)FUN_10014e110(plVar3 + 5,auStack_18,&lStackX_10);
  puVar2 = *(undefined8 **)(*plVar3 + 0x18);
  *(longlong *)(*plVar3 + 0x18) = param_1;
  if (puVar2 != (undefined8 *)0x0) {
    (**(code **)*puVar2)(puVar2,1);
  }
  return lStackX_10;
}

