// requested: netnode_exist
// resolved: netnode_exist @ 100356500


undefined1 netnode_exist(uint *param_1)

{
  undefined8 *puVar1;
  longlong lVar2;
  longlong lVar3;
  uint uVar4;
  
                    /* 0x356500  1170  netnode_exist */
  uVar4 = *param_1;
  puVar1 = *(undefined8 **)(lRam0000000101fc2c48 + 0x5e8);
  if (uVar4 != 0xffffffff) {
    *(undefined1 *)((longlong)puVar1 + 0x34) = 0;
    uVar4 = uVar4 >> 0x18 | (uVar4 & 0xff0000) >> 8 | (uVar4 & 0xff00) << 8 | uVar4 << 0x18;
    *(uint *)(puVar1 + 6) = uVar4;
    *(undefined2 *)((longlong)puVar1 + 0x2d) = 5;
    FUN_1015f1480(*puVar1);
    lVar2 = func_0x0001015f1db0(*puVar1);
    lVar3 = 0;
    if (lVar2 != 0) {
      lVar3 = lVar2 + -1;
    }
    if ((lVar3 != 0) && (*(uint *)(lVar3 + 4) == uVar4)) {
      return 1;
    }
  }
  return 0;
}

