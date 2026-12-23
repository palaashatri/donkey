// requested: auto_wait_range
// resolved: auto_wait_range @ 1000f1a70


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

longlong auto_wait_range(undefined8 param_1,undefined8 param_2)

{
  longlong lVar1;
  longlong *plVar2;
  char cVar3;
  longlong lVar4;
  
                    /* 0xf1a70  79  auto_wait_range */
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  lVar4 = 0;
  lVar1 = *(longlong *)(*plVar2 + 0x5e0);
  if (*(char *)(lVar1 + 0x5c) == '\0') {
    *(undefined1 *)(lVar1 + 0x5c) = 1;
    (*_callui)(0x19);
    cVar3 = FUN_1000eeda0(plVar2,param_1,param_2,3);
    while (cVar3 != '\0') {
      cVar3 = (*_callui)(0x1b);
      if (cVar3 != '\0') {
        lVar4 = -1;
        break;
      }
      lVar4 = lVar4 + 1;
      cVar3 = FUN_1000eeda0(plVar2,param_1,param_2,3);
    }
    *(undefined1 *)(lVar1 + 0x5c) = 0;
  }
  return lVar4;
}

