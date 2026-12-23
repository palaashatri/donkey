// requested: reset_dirtree
// resolved: reset_dirtree @ 10033c330


void reset_dirtree(longlong param_1)

{
  uint uVar1;
  longlong lVar2;
  uint uVar3;
  uint uVar4;
  
  if (*(longlong *)(param_1 + 0x30) != 0) {
    FUN_100197580(param_1 + 0x30,0);
    qfree(*(undefined8 *)(param_1 + 0x30));
    *(undefined8 *)(param_1 + 0x30) = 0;
    *(undefined8 *)(param_1 + 0x40) = 0;
  }
  if (*(longlong *)(param_1 + 0x48) != 0) {
    *(undefined8 *)(param_1 + 0x50) = 0;
    qfree();
    *(undefined8 *)(param_1 + 0x48) = 0;
    *(undefined8 *)(param_1 + 0x58) = 0;
  }
  lVar2 = FUN_1001971b0(param_1 + 0x30);
  uVar3 = *(uint *)(lVar2 + 0xb8);
  *(undefined8 *)(lVar2 + 0xb0) = 0;
  uVar4 = *(uint *)(*(longlong *)(param_1 + 0x28) + 8) & 4;
  if ((uint)(uVar4 != 0) != (uVar3 >> 2 & 1)) {
    uVar1 = uVar3 | 4;
    if (uVar4 == 0) {
      uVar1 = uVar3 & 0xfffffffb;
    }
    *(uint *)(lVar2 + 0xb8) = uVar1;
    FUN_100197240(lVar2);
    uVar3 = *(uint *)(lVar2 + 0xb8) | 1;
  }
  *(uint *)(lVar2 + 0xb8) = uVar3 | 1;
  *(undefined8 *)(param_1 + 0x60) = 0;
  *(undefined4 *)(param_1 + 0x68) = 0;
  *(undefined2 *)(param_1 + 0x6c) = 0;
  *(undefined1 *)(param_1 + 0x6e) = 1;
  if (*(longlong *)(param_1 + 0x70) != 0) {
    *(undefined8 *)(param_1 + 0x78) = 0;
    qfree();
    *(undefined8 *)(param_1 + 0x70) = 0;
    *(undefined8 *)(param_1 + 0x80) = 0;
  }
  *(undefined8 *)(param_1 + 0x88) = 0xffffffffffffffff;
  return;
}

