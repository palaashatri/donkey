// requested: get_func_qty
// resolved: get_func_qty @ 100223e40


undefined8 get_func_qty(void)

{
  longlong *plVar1;
  
                    /* 0x223e40  639  get_func_qty */
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  FUN_1002224b0(*(undefined8 *)(*plVar1 + 0x630));
  return *(undefined8 *)(*(longlong *)(*plVar1 + 0x630) + 0x20);
}

