// requested: del_selector
// resolved: del_selector @ 1000841a0


void del_selector(undefined8 param_1)

{
  undefined8 uStack_28;
  undefined8 uStack_20;
  undefined1 auStack_18 [24];
  
                    /* 0x841a0  301  del_selector */
  FUN_1000800c0(*(undefined8 *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x6c0),param_1);
  uStack_28 = 1;
  uStack_20 = 0;
  FUN_1003aea00(auStack_18,&uStack_28,7);
  func_0x000100285900(&uStack_28,1);
  return;
}

