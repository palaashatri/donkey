// requested: netnode_start
// resolved: netnode_start @ 100356a30


ulonglong netnode_start(uint *param_1)

{
  undefined8 *puVar1;
  uint uVar2;
  longlong lVar3;
  ulonglong uVar4;
  longlong lVar5;
  
                    /* 0x356a30  1201  netnode_start */
  puVar1 = *(undefined8 **)(lRam0000000101fc2c48 + 0x5e8);
  *(undefined2 *)((longlong)puVar1 + 0x2d) = 6;
  *(undefined1 *)((longlong)puVar1 + 0x34) = 0;
  *(undefined4 *)(puVar1 + 6) = 0;
  lVar3 = FUN_1015f1480(*puVar1,(longlong)puVar1 + 0x2d);
  lVar5 = 0;
  if (lVar3 != 0) {
    lVar5 = lVar3 + -1;
  }
  if (lVar5 == 0) {
    uVar4 = func_0x0001015f1db0();
    lVar5 = 0;
    if (uVar4 != 0) {
      lVar5 = uVar4 - 1;
    }
    if (lVar5 == 0) goto code_r0x000100361860;
  }
  do {
    if (*(char *)(lVar5 + 3) == '.') {
      uVar2 = *(uint *)(lVar5 + 4);
      uVar2 = uVar2 >> 0x18 | (uVar2 & 0xff0000) >> 8 | (uVar2 & 0xff00) << 8 | uVar2 << 0x18;
      *param_1 = uVar2;
      return CONCAT71((uint7)(uint3)(uVar2 >> 8),1);
    }
    uVar4 = func_0x0001015f1db0();
    lVar5 = 0;
    if (uVar4 != 0) {
      lVar5 = uVar4 - 1;
    }
  } while (lVar5 != 0);
code_r0x000100361860:
  return uVar4 & 0xffffffffffffff00;
}

