// requested: 0x1300019c0
// resolved: FUN_1300019c0 @ 1300019c0


undefined8 FUN_1300019c0(longlong param_1,longlong param_2)

{
  ushort uVar1;
  undefined1 uVar2;
  undefined1 uVar3;
  uint uVar4;
  longlong lVar5;
  
  uVar2 = func_0x000130003b0f(*(undefined8 *)(param_2 + 0x10),0);
  uVar3 = func_0x000130003b0f(*(undefined8 *)(param_2 + 0x10),1);
  uVar1 = *(ushort *)(param_2 + 0x18);
  lVar5 = *(longlong *)(param_1 + 0x10);
  if (((int)(uint)uVar1 < *(int *)(lVar5 + 0x68)) || (*(int *)(lVar5 + 0x6c) <= (int)(uint)uVar1)) {
    uVar4 = 0;
    *(undefined1 *)(param_1 + 0x8c) = 1;
  }
  else {
    uVar4 = *(uint *)(*(longlong *)(lVar5 + 0x70) + 8 +
                     (longlong)(int)((uint)uVar1 - *(int *)(lVar5 + 0x68)) * 0x10);
    *(byte *)(param_1 + 0x8c) = ~(byte)uVar4 & 1;
    if ((uVar4 >> 8 & 1) != 0) {
      FUN_130001b70(param_1,param_2,param_2 + 0x28,uVar2,1);
    }
    if ((uVar4 >> 9 & 1) != 0) {
      FUN_130001b70(param_1,param_2,param_2 + 0x50,uVar3,1);
    }
  }
  if ((uVar4 >> 0xe & 1) != 0) {
    func_0x000130003b5d(6,*(undefined8 *)(param_2 + 0x10),0);
  }
  if ((uVar4 & 4) != 0) {
    FUN_130001b70(param_1,param_2,param_2 + 0x28,uVar2,0);
  }
  if ((uVar4 & 8) != 0) {
    FUN_130001b70(param_1,param_2,param_2 + 0x50,uVar3,0);
  }
  lVar5 = (ulonglong)*(ushort *)(param_2 + 0x1a) + *(longlong *)(param_2 + 0x10);
  if ((*(short *)(param_2 + 0x18) == 0x49) && (*(longlong *)(param_2 + 0x30) == 0xfe)) {
    func_0x000130003b15(lVar5,0,2,0xffffffffffffffff);
  }
  else {
    if (*(char *)(param_1 + 0x8c) == '\0') {
      return 1;
    }
    if ((*(short *)(param_2 + 0x18) == 0x49) && (*(longlong *)(param_2 + 0x30) == 0xe8)) {
      return 1;
    }
    if ((*(char *)(param_2 + 0x29) == '\x05') && (*(char *)(param_2 + 0x48) != '\0')) {
      lVar5 = lVar5 + 2;
    }
    if ((*(char *)(param_2 + 0x51) != '\x05') || (*(char *)(param_2 + 0x70) == '\0'))
    goto code_r0x000130001b4a;
  }
  lVar5 = lVar5 + 2;
code_r0x000130001b4a:
  func_0x000130003b39(*(undefined8 *)(param_2 + 0x10),lVar5,0x15);
  return 1;
}

