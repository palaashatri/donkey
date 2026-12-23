// requested: take_memory_snapshot
// resolved: take_memory_snapshot @ 100084b60


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined8 take_memory_snapshot(uint param_1)

{
  longlong lVar1;
  char cVar2;
  undefined8 *puVar3;
  undefined8 uVar4;
  undefined8 uStackX_10;
  
                    /* 0x84b60  1767  take_memory_snapshot */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  if ((*(longlong *)(lVar1 + 0x288) == 0) || (2 < param_1)) {
    return 0;
  }
  (*_callui)(0xb,&uStackX_10);
  puVar3 = (undefined8 *)FUN_10013ab00(lVar1 + 0x538,uStackX_10);
  if ((param_1 != 2) || (uVar4 = 0, puVar3 != (undefined8 *)0x0)) {
    (*_callui)(0x2d);
    FUN_100056c60(&UNK_1019935a8);
    if (param_1 == 2) {
      show_auto(*puVar3,0);
      FUN_100066740(lVar1,puVar3,0);
    }
    else {
      puVar3 = (undefined8 *)FUN_10013a830(lVar1 + 0x538);
      while ((puVar3 != (undefined8 *)0x0 && (cVar2 = (*_callui)(0x1b), cVar2 == '\0'))) {
        if ((param_1 != 1) || ((*(byte *)((longlong)puVar3 + 0x2c) & 0x10) != 0)) {
          show_auto(*puVar3,0);
          FUN_100066740(lVar1,puVar3,0);
        }
        puVar3 = (undefined8 *)FUN_10013b240(lVar1 + 0x538,*puVar3);
      }
    }
    (*_callui)(0x18,10,0,&callui);
    (*_callui)(0x2e);
    uVar4 = 1;
  }
  return uVar4;
}

