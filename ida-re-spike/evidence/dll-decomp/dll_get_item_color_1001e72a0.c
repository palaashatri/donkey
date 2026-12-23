// requested: get_item_color
// resolved: get_item_color @ 1001e72a0


int get_item_color(undefined8 param_1)

{
  uint uVar1;
  undefined8 uVar2;
  longlong lVar3;
  int aiStackX_10 [6];
  
                    /* 0x1e72a0  668  get_item_color */
  uVar1 = get_aflags();
  if ((uVar1 >> 0x12 & 1) != 0) {
    uVar2 = ea2node(param_1);
    lVar3 = netnode_supval(uVar2,0x14,aiStackX_10,4,0x41);
    if (0 < lVar3) {
      return aiStackX_10[0] + -1;
    }
  }
  return -1;
}

