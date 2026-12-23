// requested: remove_event_listener
// resolved: remove_event_listener @ 10009f510


void remove_event_listener(undefined8 param_1)

{
  longlong lVar1;
  undefined8 uVar2;
  longlong lVar3;
  int iVar4;
  
  lVar3 = lRam0000000101fddb60;
  while (lVar3 = lVar3 + -1, -1 < lVar3) {
    lVar1 = *(longlong *)(lRam0000000101fddb58 + lVar3 * 8);
    if (lVar1 != 0) {
      uVar2 = *(undefined8 *)(lVar1 + 0x668);
      iVar4 = 0;
      do {
        FUN_1000e49d0(uVar2,iVar4,param_1);
        iVar4 = iVar4 + 1;
      } while (iVar4 < 9);
    }
  }
  return;
}

