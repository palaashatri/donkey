// requested: netnode_exist
// resolved: netnode_exist @ 100364030


undefined8 netnode_exist(longlong *param_1)

{
  undefined8 *puVar1;
  undefined8 uVar2;
  longlong lVar3;
  longlong lVar4;
  longlong lVar5;
  
                    /* 0x364030  1171  netnode_exist */
  lVar4 = *param_1;
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x6a8);
  if (lVar4 == -1) {
    return 0;
  }
  *(undefined2 *)((longlong)puVar1 + 0x35) = 10;
  uVar2 = func_0x0001003b3bd0(lVar4);
  puVar1[7] = uVar2;
  *(undefined1 *)(puVar1 + 8) = 0;
  *(short *)((longlong)puVar1 + 0x35) = *(short *)((longlong)puVar1 + 0x35) + -1;
  FUN_101608c50(*puVar1,(longlong)puVar1 + 0x35);
  lVar3 = FUN_101609580(*puVar1);
  lVar5 = 0;
  if (lVar3 != 0) {
    lVar5 = lVar3 + -1;
  }
  if (lVar5 != 0) {
    lVar4 = func_0x0001003b3bd0(lVar4);
    if (*(longlong *)(lVar5 + 4) == lVar4) {
      return 1;
    }
  }
  return 0;
}

