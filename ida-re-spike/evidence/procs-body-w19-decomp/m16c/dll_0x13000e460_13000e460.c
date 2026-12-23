// requested: 0x13000e460
// resolved: FUN_13000e460 @ 13000e460


undefined8 FUN_13000e460(longlong param_1,longlong param_2)

{
  ushort uVar1;
  longlong lVar2;
  char cVar3;
  int iVar4;
  uint uVar5;
  
  lVar2 = *(longlong *)(param_1 + 0x10);
  uVar1 = *(ushort *)(param_2 + 0x18);
  if (((int)(uint)uVar1 < *(int *)(lVar2 + 0x68)) || (*(int *)(lVar2 + 0x6c) <= (int)(uint)uVar1)) {
    uVar5 = 0;
  }
  else {
    uVar5 = *(uint *)(*(longlong *)(lVar2 + 0x70) + 8 +
                     (longlong)(int)((uint)uVar1 - *(int *)(lVar2 + 0x68)) * 0x10);
  }
  *(byte *)(param_1 + 0x214) = ~(byte)uVar5 & 1;
  if ((*(ushort *)(param_2 + 0x1e) & 0x100) == 0) {
    if ((uVar5 & 0x100) != 0) {
      FUN_13000e690(param_1,param_2,param_2 + 0x28,1);
    }
    if ((uVar5 >> 9 & 1) != 0) {
      FUN_13000e690(param_1,param_2,param_2 + 0x50,1);
    }
    if ((uVar5 >> 10 & 1) != 0) {
      FUN_13000e690(param_1,param_2,param_2 + 0x78,1);
    }
    if ((uVar5 & 4) != 0) {
      FUN_13000e690(param_1,param_2,param_2 + 0x28,0);
    }
    if ((uVar5 & 8) != 0) {
      FUN_13000e690(param_1,param_2,param_2 + 0x50,0);
    }
    if ((uVar5 & 0x10) != 0) {
      FUN_13000e690(param_1,param_2,param_2 + 0x78,0);
    }
  }
  else {
    if ((uVar5 & 0x100) != 0) {
      FUN_13000e690(param_1,param_2,param_2 + 0x50,1);
    }
    if ((uVar5 & 4) != 0) {
      FUN_13000e690(param_1,param_2,param_2 + 0x50,0);
    }
  }
  if ((uVar5 >> 0xe & 1) != 0) {
    func_0x00013001261c(6,*(undefined8 *)(param_2 + 0x10),0);
  }
  if (*(char *)(param_1 + 0x214) != '\0') {
    func_0x0001300125e6(*(longlong *)(param_2 + 0x10),
                        (ulonglong)*(ushort *)(param_2 + 0x1a) + *(longlong *)(param_2 + 0x10),0x15)
    ;
  }
  cVar3 = func_0x000130012592(10,0x1000);
  if ((cVar3 != '\0') && (iVar4 = func_0x000130012616(), iVar4 == 0x28)) {
    if (*(char *)(param_1 + 0x214) != '\0') {
      FUN_13000f440(param_1,param_2);
      return 1;
    }
    func_0x00013001263a(*(undefined8 *)(param_2 + 0x10));
  }
  return 1;
}

