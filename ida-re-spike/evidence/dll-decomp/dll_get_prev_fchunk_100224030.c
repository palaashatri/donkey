// requested: get_prev_fchunk
// resolved: get_prev_fchunk @ 100224030


undefined8 get_prev_fchunk(undefined8 param_1)

{
  undefined8 *puVar1;
  longlong *plVar2;
  longlong lVar3;
  uint uVar4;
  ulonglong uVar5;
  undefined8 uVar6;
  undefined8 unaff_RBX;
  
                    /* 0x224030  746  get_prev_fchunk */
  lVar3 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  uVar4 = FUN_10013aa60(lVar3 + 0x588,param_1);
  uVar5 = (ulonglong)uVar4;
  plVar2 = *(longlong **)(lVar3 + 0x5a8);
  if (plVar2 == (longlong *)0x0) {
    return 0;
  }
  if (*(uint *)(plVar2 + 1) <= uVar4) {
    uVar5 = plVar2[1];
  }
  uVar6 = 0;
  puVar1 = (undefined8 *)(*plVar2 + uVar5 * 0x10);
  if (puVar1 != (undefined8 *)(plVar2[1] * 0x10 + *plVar2)) {
    uVar6 = *puVar1;
    FUN_10013bf70(plVar2 + 8,lVar3 + 0x588,uVar6,lVar3 + 0x588,unaff_RBX);
  }
  return uVar6;
}

