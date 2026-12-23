// requested: set_selector
// resolved: set_selector @ 100084950


undefined8 set_selector(longlong param_1,longlong param_2)

{
  undefined8 uVar1;
  undefined8 uStack_28;
  undefined8 uStack_20;
  undefined1 auStack_18 [24];
  
                    /* 0x84950  1684  set_selector */
  uVar1 = *(undefined8 *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x6c0);
  if (param_1 == param_2) {
    FUN_1000800c0(uVar1);
  }
  else {
    FUN_100081b90(uVar1,param_1,param_2,1);
  }
  uStack_28 = 1;
  uStack_20 = 0;
  FUN_1003aea00(auStack_18,&uStack_28,7);
  mark_builtin_widgets(&uStack_28,1);
  return 1;
}

