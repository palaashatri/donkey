// requested: set_item_color
// resolved: set_item_color @ 1001e7c90


void set_item_color(undefined8 param_1,int param_2)

{
  uint uVar1;
  undefined8 uVar2;
  int aiStackX_10 [6];
  
                    /* 0x1e7c90  1650  set_item_color */
  if (param_2 == -1) {
    uVar1 = func_0x00010007c440();
    if ((uVar1 >> 0x12 & 1) == 0) {
      return;
    }
    func_0x00010007b9a0(param_1,0x40000);
    uVar2 = ea2node(param_1);
    func_0x000100364590(uVar2,0x14,0x41);
    FUN_10006c370(0x3b,param_1,0xffffffff);
    if (pcRam0000000101fddab8 == (code *)0x0) {
      return;
    }
  }
  else {
    func_0x00010007e680(param_1,0x40000);
    aiStackX_10[0] = param_2 + 1;
    uVar2 = ea2node(param_1);
    netnode_supset(uVar2,0x14,aiStackX_10,4,0x41);
    FUN_10006c370(0x3b,param_1,param_2);
    if (pcRam0000000101fddab8 == (code *)0x0) {
      return;
    }
  }
  (*pcRam0000000101fddab8)(param_1,1);
  return;
}

