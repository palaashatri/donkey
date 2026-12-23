// requested: getn_hidden_range
// resolved: getn_hidden_range @ 10007cd40


undefined8 getn_hidden_range(uint param_1)

{
  undefined8 *puVar1;
  longlong *plVar2;
  ulonglong uVar3;
  undefined8 uVar4;
  
                    /* 0x7cd40  854  getn_hidden_range */
  plVar2 = *(longlong **)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x4b8);
  if (plVar2 == (longlong *)0x0) {
    return 0;
  }
  if (param_1 < *(uint *)(plVar2 + 1)) {
    uVar3 = (ulonglong)param_1;
  }
  else {
    uVar3 = plVar2[1];
  }
  uVar4 = 0;
  puVar1 = (undefined8 *)(*plVar2 + uVar3 * 0x10);
  if (puVar1 != (undefined8 *)(plVar2[1] * 0x10 + *plVar2)) {
    uVar4 = *puVar1;
    FUN_10013bf70(plVar2 + 8,*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x498,uVar4);
  }
  return uVar4;
}

