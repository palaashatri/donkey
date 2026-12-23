// requested: unregister_post_event_visitor
// resolved: unregister_post_event_visitor @ 1000e55e0


undefined4 unregister_post_event_visitor(undefined4 param_1,undefined8 param_2)

{
  char cVar1;
  int iVar2;
  int iVar3;
  undefined8 uStack_38;
  undefined8 uStack_30;
  undefined8 uStack_28;
  undefined4 uStack_20;
  undefined1 uStack_1c;
  
                    /* 0xe55e0  1834  unregister_post_event_visitor */
  iVar2 = 0;
  uStack_38 = 0;
  uStack_28 = 0;
  uStack_20 = 1;
  uStack_1c = 0;
  uStack_30 = param_2;
  cVar1 = func_0x00010009ef90();
  if ((cVar1 != '\0') && (*(longlong *)(lRam0000000101fddb40 + 0x690) != 0)) {
    iVar2 = FUN_1000e4810(*(longlong *)(lRam0000000101fddb40 + 0x690) + 8,param_1,0,&uStack_38,1);
  }
  if (lRam0000000101fddb78 != 0) {
    qmutex_lock();
  }
  iVar3 = FUN_1000e4810(0x101fddb80,param_1,0,&uStack_38,1);
  if (lRam0000000101fddb78 != 0) {
    qmutex_unlock();
  }
  return CONCAT31((int3)((uint)(iVar3 + iVar2) >> 8),iVar3 + iVar2 != 0);
}

