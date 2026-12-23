// requested: hexplace_t__adjust
// resolved: hexplace_t__adjust @ 10011dd60


void hexplace_t__adjust(longlong param_1,longlong *param_2)

{
  longlong lVar1;
  char cVar2;
  int iVar3;
  ulonglong uVar4;
  ulonglong uVar5;
  
                    /* 0x11dd60  868  hexplace_t__adjust */
  uVar4 = *(ulonglong *)(param_1 + 0x10);
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  if (uVar4 != 0xffffffffffffffff) {
    uVar5 = 0x100000000;
    if (*(int *)(*(longlong *)(lVar1 + 0x18) + 0x18) == 8) {
      uVar5 = 0xffffffffffffffff;
    }
    if (uVar4 == uVar5) {
      uVar4 = 0xffffffffffffffff;
    }
    cVar2 = FUN_100070980(lVar1,uVar4);
    uVar5 = uVar4;
    if ((cVar2 == '\0') && (uVar5 = FUN_100073ac0(lVar1,uVar4), uVar5 == 0xffffffffffffffff)) {
      uVar5 = FUN_1000750e0(lVar1,uVar4);
    }
    if (uVar5 != 0xffffffffffffffff) {
      iVar3 = (**(code **)(*param_2 + 0x40))(param_2);
      if (iVar3 == -1) {
        iVar3 = (**(code **)(*param_2 + 0x48))(param_2,uVar5);
      }
      *(ulonglong *)(param_1 + 0x18) = (longlong)-iVar3 & uVar5;
      *(ulonglong *)(param_1 + 0x10) = (longlong)-iVar3 & uVar5;
    }
  }
  return;
}

