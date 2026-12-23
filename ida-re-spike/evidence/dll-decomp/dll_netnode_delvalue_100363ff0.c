// requested: netnode_delvalue
// resolved: netnode_delvalue @ 100363ff0


ulonglong netnode_delvalue(longlong param_1)

{
  ushort *puVar1;
  char *pcVar2;
  longlong *plVar3;
  longlong lVar4;
  code *pcVar5;
  byte bVar6;
  ulonglong in_RAX;
  ulonglong uVar7;
  longlong lStack_28;
  undefined8 uStack_20;
  undefined8 uStack_18;
  
                    /* 0x363ff0  1169  netnode_delvalue */
  plVar3 = *(longlong **)(lRam0000000101fddb40 + 0x6a8);
  if (param_1 == -1) {
    return in_RAX & 0xffffffffffffff00;
  }
  puVar1 = (ushort *)((longlong)plVar3 + 0x35);
  *puVar1 = 10;
  uVar7 = func_0x0001003b3bd0(param_1);
  plVar3[7] = uVar7;
  *(undefined1 *)(plVar3 + 8) = 0x56;
  lVar4 = *plVar3;
  if ((*(char *)(lVar4 + 0x1764) != '\0') && (uVar7 = must_journal(), (char)uVar7 != '\0')) {
    lStack_28 = 0;
    uStack_20 = 0;
    uStack_18 = 0;
    bVar6 = FUN_101609c30(lVar4,puVar1,&lStack_28);
    if (bVar6 != 0) {
      func_0x00010010e9f0(1,lStack_28,uStack_20);
    }
    if (lStack_28 != 0) {
      uStack_20 = 0;
      func_0x0001003afc60();
    }
    return (ulonglong)bVar6;
  }
  pcVar2 = (char *)(lVar4 + 0x16ac);
  if (*pcVar2 != '\0') {
    *pcVar2 = '\0';
    if ((*(byte *)(lVar4 + 0x654) & 2) != 0) {
      iRam0000000101feed28 = 0x13;
      FUN_101606650(0x13,0);
      pcVar5 = (code *)swi(3);
      uVar7 = (*pcVar5)();
      return uVar7;
    }
    if ((*(longlong *)(lVar4 + 8) != 0) && (*(int *)(lVar4 + 0x18) != 0)) {
      if (iRam0000000101feed28 == 0x15) {
        FUN_101606650(0x15,0);
        pcVar5 = (code *)swi(3);
        uVar7 = (*pcVar5)();
        return uVar7;
      }
      if (0x204 < *puVar1) {
        iRam0000000101feed28 = 0x12;
        FUN_101606650(0x12,0);
        pcVar5 = (code *)swi(3);
        uVar7 = (*pcVar5)();
        return uVar7;
      }
      *(undefined8 *)(lVar4 + 0x30) = 0;
      *(undefined4 *)(lVar4 + 0x64c) = 0;
      *(undefined2 *)(lVar4 + 0x40) = 0;
      if (*(longlong *)(lVar4 + 0x30) != 0) {
        *(undefined8 *)(*(longlong *)(lVar4 + 0x30) + 8) = 0;
      }
      cRam0000000101feedd0 = '\0';
      bVar6 = FUN_101609d70();
      if (cRam0000000101feedd0 != '\0') {
        FUN_10160c670(lVar4,1);
        *(undefined2 *)(lVar4 + 0x662) = 0;
        cRam0000000101feedd0 = '\0';
      }
      *(undefined1 *)(lVar4 + 0x107c) = 0;
      *(undefined8 *)(lVar4 + 0x30) = 0;
      *(undefined4 *)(lVar4 + 0x64c) = 0;
      *(undefined2 *)(lVar4 + 0x40) = 0;
      if (*(longlong *)(lVar4 + 0x30) != 0) {
        *(undefined8 *)(*(longlong *)(lVar4 + 0x30) + 8) = 0;
      }
      *pcVar2 = '\x01';
      return (ulonglong)bVar6;
    }
    *pcVar2 = '\x01';
  }
  return uVar7 & 0xffffffffffffff00;
}

