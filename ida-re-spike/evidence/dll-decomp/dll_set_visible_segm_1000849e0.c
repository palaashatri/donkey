// requested: set_visible_segm
// resolved: set_visible_segm @ 1000849e0


void set_visible_segm(longlong param_1,char param_2)

{
  longlong lVar1;
  ushort uVar2;
  
                    /* 0x849e0  1703  set_visible_segm */
  if (param_1 == 0) {
    return;
  }
  uVar2 = *(ushort *)(param_1 + 0x2c) | 4;
  if (param_2 != '\0') {
    uVar2 = *(ushort *)(param_1 + 0x2c) & 0xfffb;
  }
  *(ushort *)(param_1 + 0x2c) = uVar2;
  update_segm();
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  *(undefined8 *)(lVar1 + 0x510) = 0;
  *(undefined8 *)(lVar1 + 0x518) = 0xffffffffffffffff;
  *(undefined8 *)(lVar1 + 0x528) = 0xffffffffffffffff;
  *(undefined8 *)(lVar1 + 0x520) = 0xffffffffffffffff;
  return;
}

