// requested: 0x130009fd0
// resolved: FUN_130009fd0 @ 130009fd0


undefined8 FUN_130009fd0(longlong param_1,longlong param_2)

{
  ushort uVar1;
  longlong lVar2;
  undefined1 uVar3;
  undefined1 uVar4;
  undefined1 uVar5;
  char cVar6;
  int iVar7;
  undefined8 uVar8;
  uint uVar9;
  undefined8 uStackX_8;
  
  lVar2 = *(longlong *)(param_1 + 0x10);
  uVar1 = *(ushort *)(param_2 + 0x18);
  if (((int)(uint)uVar1 < *(int *)(lVar2 + 0x68)) || (*(int *)(lVar2 + 0x6c) <= (int)(uint)uVar1)) {
    uVar9 = 0;
  }
  else {
    uVar9 = *(uint *)(*(longlong *)(lVar2 + 0x70) + 8 +
                     (longlong)(int)((uint)uVar1 - *(int *)(lVar2 + 0x68)) * 0x10);
  }
  uVar3 = func_0x00013000f06e(*(undefined8 *)(param_2 + 0x10),0);
  uVar4 = func_0x00013000f06e(*(undefined8 *)(param_2 + 0x10),1);
  uVar5 = func_0x00013000f06e(*(undefined8 *)(param_2 + 0x10),2);
  *(byte *)(param_1 + 0xe5) = ~(byte)uVar9 & 1;
  if ((uVar9 >> 8 & 1) != 0) {
    FUN_13000ab10(param_1,param_2,param_2 + 0x28,uVar3,1);
  }
  if ((uVar9 >> 9 & 1) != 0) {
    FUN_13000ab10(param_1,param_2,param_2 + 0x50,uVar4,1);
  }
  if ((uVar9 >> 10 & 1) != 0) {
    FUN_13000ab10(param_1,param_2,param_2 + 0x78,uVar5,1);
  }
  if ((uVar9 & 4) != 0) {
    FUN_13000ab10(param_1,param_2,param_2 + 0x28,uVar3,0);
  }
  if ((uVar9 & 8) != 0) {
    FUN_13000ab10(param_1,param_2,param_2 + 0x50,uVar4,0);
  }
  if ((uVar9 & 0x10) != 0) {
    FUN_13000ab10(param_1,param_2,param_2 + 0x78,uVar5,0);
  }
  if (((((*(byte *)(param_1 + 0xe0) & 8) != 0) && (*(short *)(param_2 + 0x18) == 0x32)) &&
      (*(char *)(param_2 + 0x51) == '\x01')) && ((ushort)(*(short *)(param_2 + 0x56) - 0x2fU) < 2))
  {
    uStackX_8 = 0xffffffffffffffff;
    uVar8 = FUN_13000a5a0(param_1,&uStackX_8,param_2,param_2 + 0x28);
    func_0x00013000f0f8((ulonglong)*(ushort *)(param_2 + 0x1a) + *(longlong *)(param_2 + 0x10),
                        *(undefined2 *)(param_2 + 0x56),uStackX_8,
                        (int)CONCAT71((int7)((ulonglong)uVar8 >> 8),(char)uVar8 + '\x01') * 2,0);
  }
  cVar6 = func_0x00013000f03e(*(undefined8 *)(param_2 + 0x10));
  if (cVar6 == '\x01') {
    *(undefined1 *)(param_1 + 0xe5) = 0;
  }
  if (*(char *)(param_1 + 0xe5) != '\0') {
    func_0x00013000f08c(*(longlong *)(param_2 + 0x10),
                        (ulonglong)*(ushort *)(param_2 + 0x1a) + *(longlong *)(param_2 + 0x10),0x15)
    ;
  }
  cVar6 = func_0x00013000f038(10,0x1000);
  if (cVar6 != '\0') {
    iVar7 = func_0x00013000f0d4();
    if (iVar7 == 0x28) {
      if (*(char *)(param_1 + 0xe5) == '\0') {
        func_0x00013000f0f2(*(undefined8 *)(param_2 + 0x10));
      }
      else {
        FUN_13000c4b0(param_1,param_2);
      }
    }
  }
  return 1;
}

