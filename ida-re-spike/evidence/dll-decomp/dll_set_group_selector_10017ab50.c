// requested: set_group_selector
// resolved: set_group_selector @ 10017ab50


undefined8 set_group_selector(undefined8 param_1,undefined8 param_2)

{
  longlong lVar1;
  longlong lVar2;
  
                    /* 0x17ab50  1636  set_group_selector */
  lVar1 = *(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x648);
  if (*(uint *)(lVar1 + 0x88) < 8) {
    lVar2 = (longlong)(int)(*(uint *)(lVar1 + 0x88) * 2);
    *(undefined8 *)(lVar1 + 8 + lVar2 * 8) = param_1;
    *(undefined8 *)(lVar1 + 0x10 + lVar2 * 8) = param_2;
    *(int *)(lVar1 + 0x88) = *(int *)(lVar1 + 0x88) + 1;
    func_0x00010010e9f0(0xaf,0,0);
    FUN_10017aa20(lVar1);
    return 1;
  }
  return 0;
}

