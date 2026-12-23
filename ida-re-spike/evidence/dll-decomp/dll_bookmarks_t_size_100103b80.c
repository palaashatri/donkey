// requested: bookmarks_t_size
// resolved: bookmarks_t_size @ 100103b80


undefined4 bookmarks_t_size(undefined8 param_1,undefined8 param_2)

{
  undefined4 uVar1;
  undefined8 auStackX_18 [2];
  undefined8 uStack_38;
  undefined8 uStack_30;
  undefined8 uStack_20;
  byte bStack_14;
  
                    /* 0x103b80  108  bookmarks_t_size */
  FUN_1000fa460(&uStack_38,**(undefined8 **)(lRam0000000101fddb40 + 0x668),param_1,param_2,0);
  if ((bStack_14 & 1) == 0) {
    uVar1 = 0;
  }
  else {
    auStackX_18[0] = uStack_20;
    uVar1 = func_0x000100363820(auStackX_18,uStack_38,1,0x41);
  }
  func_0x0001003afc60(uStack_30);
  return uVar1;
}

