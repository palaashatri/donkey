// requested: bookmarks_t_get_desc
// resolved: bookmarks_t_get_desc @ 100103890


undefined8 bookmarks_t_get_desc(longlong param_1,undefined8 param_2,uint param_3,undefined8 param_4)

{
  uint uVar1;
  undefined8 uVar2;
  undefined8 uStack_38;
  undefined8 uStack_30;
  undefined8 uStack_28;
  undefined8 uStack_18;
  byte bStack_c;
  
                    /* 0x103890  104  bookmarks_t_get_desc */
  FUN_1000fa460(&uStack_30,uRam0000000101fddb40,param_2,param_4,0);
  if ((bStack_c & 1) != 0) {
    uStack_38 = uStack_18;
    uVar1 = func_0x000100363820(&uStack_38,uStack_30,1,0x41);
    if (param_3 < uVar1) {
      if (param_1 != 0) {
        netnode_qsupstr(uStack_18,param_1,param_3,0x52);
      }
      uVar2 = 1;
      goto code_r0x00010010390b;
    }
  }
  uVar2 = 0;
code_r0x00010010390b:
  func_0x0001003afc60(uStack_28);
  return uVar2;
}

