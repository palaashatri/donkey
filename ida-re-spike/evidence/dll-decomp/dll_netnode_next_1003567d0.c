// requested: netnode_next
// resolved: netnode_next @ 1003567d0


ulonglong netnode_next(uint *param_1)

{
  undefined8 *puVar1;
  uint uVar2;
  ulonglong uVar3;
  longlong lVar4;
  
                    /* 0x3567d0  1187  netnode_next */
  puVar1 = *(undefined8 **)(lRam0000000101fc2c48 + 0x5e8);
  uVar2 = *param_1;
  *(undefined2 *)((longlong)puVar1 + 0x2d) = 6;
  *(undefined1 *)((longlong)puVar1 + 0x34) = 0xff;
  *(uint *)(puVar1 + 6) =
       uVar2 >> 0x18 | (uVar2 & 0xff0000) >> 8 | (uVar2 & 0xff00) << 8 | uVar2 << 0x18;
  *(undefined2 *)((longlong)puVar1 + 0x2d) = 10;
  *(undefined4 *)((longlong)puVar1 + 0x35) = 0xffffffff;
  FUN_1015f1480(*puVar1);
  while( true ) {
    uVar3 = func_0x0001015f1db0();
    lVar4 = 0;
    if (uVar3 != 0) {
      lVar4 = uVar3 - 1;
    }
    if ((lVar4 == 0) || ('.' < *(char *)(lVar4 + 3))) break;
    uVar2 = *(uint *)(lVar4 + 4);
    uVar2 = uVar2 >> 0x18 | (uVar2 & 0xff0000) >> 8 | (uVar2 & 0xff00) << 8 | uVar2 << 0x18;
    if (uVar2 != *param_1) {
      *param_1 = uVar2;
      return CONCAT71((uint7)(uint3)(uVar2 >> 8),1);
    }
  }
  return uVar3 & 0xffffffffffffff00;
}

