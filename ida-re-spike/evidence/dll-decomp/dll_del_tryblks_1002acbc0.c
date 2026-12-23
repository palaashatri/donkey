// requested: del_tryblks
// resolved: del_tryblks @ 1002acbc0


void del_tryblks(undefined8 param_1)

{
  longlong lVar1;
  
                    /* 0x2acbc0  310  del_tryblks */
  lVar1 = *(longlong *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x710);
  FUN_10006c370(0x2f,param_1);
  FUN_1002a8180(lVar1,param_1);
  FUN_1002ab7c0(lVar1,param_1);
  *(undefined8 *)(lVar1 + 0x40) = 0xffffffffffffffff;
  *(undefined8 *)(lVar1 + 0x48) = 0xffffffffffffffff;
  return;
}

