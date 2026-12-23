// requested: get_auto_display
// resolved: get_auto_display @ 1000f1ae0


undefined8 get_auto_display(undefined8 *param_1)

{
  longlong lVar1;
  undefined8 uVar2;
  char cVar3;
  
                    /* 0xf1ae0  533  get_auto_display */
  cVar3 = func_0x00010009ef90();
  if (cVar3 == '\0') {
    if (param_1 != (undefined8 *)0x0) {
      *param_1 = 0;
      param_1[1] = 0xffffffffffffffff;
      param_1[2] = 0;
    }
    return 0;
  }
  if (param_1 != (undefined8 *)0x0) {
    lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x5e0);
    uVar2 = *(undefined8 *)(lVar1 + 0x10);
    *param_1 = *(undefined8 *)(lVar1 + 8);
    param_1[1] = uVar2;
    param_1[2] = *(undefined8 *)(lVar1 + 0x18);
  }
  return 1;
}

