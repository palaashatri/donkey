// requested: request_refresh
// resolved: request_refresh @ 100285bb0


void request_refresh(ulonglong param_1,char param_2)

{
  longlong lVar1;
  
                    /* 0x285bb0  1570  request_refresh */
  lVar1 = *(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x688);
  if (param_2 == '\0') {
    *(ulonglong *)(lVar1 + 0x20) = ~param_1 & *(ulonglong *)(lVar1 + 0x20);
    *(undefined8 *)(lVar1 + 0x28) = *(undefined8 *)(lVar1 + 0x28);
    return;
  }
  *(ulonglong *)(lVar1 + 0x20) = *(ulonglong *)(lVar1 + 0x20) | param_1;
  *(undefined8 *)(lVar1 + 0x28) = *(undefined8 *)(lVar1 + 0x28);
  return;
}

