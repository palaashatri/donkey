// requested: reset_undo
// resolved: reset_undo @ 10010edd0


void reset_undo(void)

{
  longlong lVar1;
  
                    /* 0x10edd0  1572  reset_undo */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x718);
  FUN_10010d570(lVar1 + 8);
  *(undefined8 *)(lVar1 + 0x20) = *(undefined8 *)(lVar1 + 8);
  *(undefined8 *)(lVar1 + 0x68) = 0;
  *(undefined1 *)(lVar1 + 0x78) = 0;
  return;
}

