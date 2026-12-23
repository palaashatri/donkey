// requested: udm_t__compare_with
// resolved: udm_t__compare_with @ 1000e3070


undefined1 udm_t__compare_with(undefined8 param_1,undefined8 param_2,undefined4 param_3)

{
  undefined1 uVar1;
  longlong alStack_38 [4];
  undefined4 uStack_18;
  
                    /* 0xe3070  1810  udm_t__compare_with */
  alStack_38[0] = 0;
  alStack_38[1] = 0;
  alStack_38[0] = FUN_1015ef998(0x28);
  *(longlong *)alStack_38[0] = alStack_38[0];
  *(longlong *)(alStack_38[0] + 8) = alStack_38[0];
  *(longlong *)(alStack_38[0] + 0x10) = alStack_38[0];
  *(undefined2 *)(alStack_38[0] + 0x18) = 0x101;
  alStack_38[2] = 0;
  alStack_38[3] = 0;
  uStack_18 = 0;
  uVar1 = FUN_1000cccb0(*(undefined8 *)(lRam0000000101fddb40 + 0x700),alStack_38,param_1,param_2,
                        param_3);
  FUN_100064250(alStack_38);
  return uVar1;
}

