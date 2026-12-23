// requested: del_item_color
// resolved: del_item_color @ 1001e6f10


undefined8 del_item_color(undefined8 param_1)

{
  uint uVar1;
  undefined8 uVar2;
  
                    /* 0x1e6f10  289  del_item_color */
  uVar1 = func_0x00010007c440();
  if ((uVar1 >> 0x12 & 1) == 0) {
    return 0;
  }
  clr_abits(param_1,0x40000);
  uVar2 = ea2node(param_1);
  func_0x000100364590(uVar2,0x14,0x41);
  FUN_10006c370(0x3b,param_1,0xffffffff);
  if (pcRam0000000101fddab8 != (code *)0x0) {
    (*pcRam0000000101fddab8)(param_1,1);
  }
  return 1;
}

