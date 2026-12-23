// requested: get_prev_hidden_range
// resolved: get_prev_hidden_range @ 10007c920


undefined8 get_prev_hidden_range(undefined8 param_1)

{
  undefined8 *puVar1;
  longlong lVar2;
  longlong *plVar3;
  uint uVar4;
  ulonglong uVar5;
  undefined8 unaff_RBX;
  undefined8 uVar6;
  
                    /* 0x7c920  750  get_prev_hidden_range */
  lVar2 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  uVar4 = FUN_10013aa60(lVar2 + 0x498,param_1);
  plVar3 = *(longlong **)(lVar2 + 0x4b8);
  if (plVar3 == (longlong *)0x0) {
    return 0;
  }
  if (uVar4 < *(uint *)(plVar3 + 1)) {
    uVar5 = (ulonglong)uVar4;
  }
  else {
    uVar5 = plVar3[1];
  }
  uVar6 = 0;
  puVar1 = (undefined8 *)(*plVar3 + uVar5 * 0x10);
  if (puVar1 != (undefined8 *)(plVar3[1] * 0x10 + *plVar3)) {
    uVar6 = *puVar1;
    FUN_10013bf70(plVar3 + 8,lVar2 + 0x498,uVar6,lVar2 + 0x498,unaff_RBX);
  }
  return uVar6;
}

