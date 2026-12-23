// requested: compare_tinfo
// resolved: compare_tinfo @ 1000e1680


undefined1 compare_tinfo(undefined8 param_1,undefined8 param_2,undefined4 param_3)

{
  longlong *plVar1;
  undefined1 uVar2;
  longlong alStack_48 [4];
  undefined4 uStack_28;
  
                    /* 0xe1680  197  compare_tinfo */
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  alStack_48[0] = 0;
  alStack_48[1] = 0;
  alStack_48[0] = FUN_1015ef998(0x28);
  *(longlong *)alStack_48[0] = alStack_48[0];
  *(longlong *)(alStack_48[0] + 8) = alStack_48[0];
  *(longlong *)(alStack_48[0] + 0x10) = alStack_48[0];
  *(undefined2 *)(alStack_48[0] + 0x18) = 0x101;
  alStack_48[2] = 0;
  alStack_48[3] = 0;
  uStack_28 = 0;
  uVar2 = FUN_1000cc040(*(undefined8 *)(*plVar1 + 0x700),alStack_48,param_1,param_2,param_3);
  FUN_100064250(alStack_48);
  return uVar2;
}

