// requested: calc_bg_color
// resolved: calc_bg_color @ 1000a52a0


ulonglong calc_bg_color(undefined8 param_1)

{
  char cVar1;
  longlong lVar2;
  ulonglong uVar3;
  longlong lVar4;
  uint auStackX_10 [2];
  
                    /* 0xa52a0  122  calc_bg_color */
  auStackX_10[0] = 0xffffffff;
  lVar4 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  lVar2 = FUN_10004bce0(0x36,auStackX_10,param_1);
  if (lVar2 == 1) goto code_r0x0001000a53c2;
  lVar2 = get_current_config();
  cVar1 = netnode_charval(*(undefined8 *)(*(longlong *)(lRam0000000101fddb40 + 600) + 0x68),param_1,
                          0x100);
  if (cVar1 == '\x01') {
    uVar3 = (ulonglong)*(uint *)(lVar2 + 0x110);
code_r0x0001000a533a:
    auStackX_10[0] = (uint)uVar3;
  }
  else {
    if (cVar1 == '\x02') {
      uVar3 = (ulonglong)*(uint *)(lVar2 + 0x114);
      goto code_r0x0001000a533a;
    }
    if (cVar1 == '\x03') {
      uVar3 = (ulonglong)*(uint *)(lVar2 + 0x118);
      goto code_r0x0001000a533a;
    }
    uVar3 = (ulonglong)auStackX_10[0];
  }
  if ((int)uVar3 != -1) {
    return uVar3;
  }
  uVar3 = get_item_color(param_1);
  auStackX_10[0] = (uint)uVar3;
  if (auStackX_10[0] != 0xffffffff) {
    return uVar3;
  }
  lVar2 = func_0x00010006dca0(lVar4,param_1);
  if (lVar2 != 0) {
    auStackX_10[0] = *(uint *)(lVar2 + 0x2c);
  }
  if (auStackX_10[0] != 0xffffffff) {
    return (ulonglong)auStackX_10[0];
  }
  lVar2 = FUN_10021b5c0(lVar4,param_1);
  if (lVar2 != 0) {
    auStackX_10[0] = *(uint *)(lVar2 + 0x40);
  }
  if (auStackX_10[0] != 0xffffffff) {
    return (ulonglong)auStackX_10[0];
  }
  lVar4 = FUN_10013ab00(lVar4 + 0x538,param_1);
  if (lVar4 != 0) {
    return (ulonglong)*(uint *)(lVar4 + 0xbc);
  }
code_r0x0001000a53c2:
  return (ulonglong)auStackX_10[0];
}

