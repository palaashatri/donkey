// requested: compact_til
// resolved: compact_til @ 100284cb0


void compact_til(longlong param_1)

{
  char cVar1;
  char cVar2;
  char cVar3;
  
                    /* 0x284cb0  194  compact_til */
  if (param_1 == 0) {
    param_1 = *(longlong *)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 8);
  }
  cVar1 = FUN_100279010(*(undefined8 *)(param_1 + 0x38));
  cVar2 = FUN_100279010(*(undefined8 *)(param_1 + 0x40));
  cVar3 = FUN_100279010(*(undefined8 *)(param_1 + 0x48));
  if (cVar3 != '\0' || (cVar2 != '\0' || cVar1 != '\0')) {
    *(uint *)(param_1 + 0x20) = *(uint *)(param_1 + 0x20) | 0x40;
  }
  return;
}

