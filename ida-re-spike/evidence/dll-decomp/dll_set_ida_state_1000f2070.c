// requested: set_ida_state
// resolved: set_ida_state @ 1000f2070


undefined4 set_ida_state(undefined4 param_1)

{
  undefined4 uVar1;
  longlong lVar2;
  char cVar3;
  
                    /* 0xf2070  1639  set_ida_state */
  cVar3 = func_0x00010009ef90();
  if (cVar3 == '\0') {
    return 0;
  }
  lVar2 = *(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x5e0);
  uVar1 = *(undefined4 *)(lVar2 + 0x18);
  *(undefined4 *)(lVar2 + 0x18) = param_1;
  return uVar1;
}

