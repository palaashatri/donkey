// requested: set_segm_base
// resolved: set_segm_base @ 10020eee0


undefined8 set_segm_base(longlong param_1,longlong param_2)

{
  undefined8 *puVar1;
  undefined8 uVar2;
  char cVar3;
  longlong lVar4;
  undefined8 uVar5;
  
                    /* 0x20eee0  1677  set_segm_base */
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  if (param_1 == 0) {
    return 0;
  }
  lVar4 = FUN_1000835f0(puVar1,*(undefined8 *)(param_1 + 0x30));
  if (lVar4 != param_2) {
    uVar2 = *(undefined8 *)(param_1 + 0x30);
    uVar5 = FUN_10020e960(puVar1,param_2);
    *(undefined8 *)(param_1 + 0x30) = uVar5;
    cVar3 = FUN_100081d40(puVar1,uVar2);
    if (cVar3 == '\0') {
      FUN_100080190(puVar1,uVar2);
    }
    func_0x000100080f60(*puVar1);
  }
  return 1;
}

