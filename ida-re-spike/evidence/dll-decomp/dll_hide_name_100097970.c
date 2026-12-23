// requested: hide_name
// resolved: hide_name @ 100097970


void hide_name(undefined8 param_1)

{
  undefined8 uStack_28;
  undefined8 uStack_20;
  undefined1 auStack_18 [16];
  
                    /* 0x97970  892  hide_name */
  func_0x00010014ccd0(**(undefined8 **)(lRam0000000101fddb40 + 0x668),param_1);
  FUN_100111790(2,0,param_1);
  uStack_28 = 1;
  uStack_20 = 0;
  FUN_1003aea00(auStack_18,&uStack_28,2);
  func_0x000100285900(&uStack_28,1);
  return;
}

