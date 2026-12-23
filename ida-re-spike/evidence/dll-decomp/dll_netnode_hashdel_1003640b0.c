// requested: netnode_hashdel
// resolved: netnode_hashdel @ 1003640b0


ulonglong netnode_hashdel(longlong param_1,longlong param_2,undefined1 param_3)

{
  ushort *puVar1;
  longlong *plVar2;
  code *pcVar3;
  char cVar4;
  byte bVar5;
  ulonglong in_RAX;
  longlong lVar6;
  ulonglong uVar7;
  ulonglong uVar8;
  longlong lVar9;
  ulonglong uVar10;
  longlong lStack_28;
  undefined8 uStack_20;
  undefined8 uStack_18;
  
                    /* 0x3640b0  1174  netnode_hashdel */
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x6a8);
  if ((param_1 == -1) || (param_2 == 0)) {
    uVar7 = in_RAX & 0xffffffffffffff00;
  }
  else {
    puVar1 = (ushort *)((longlong)plVar2 + 0x35);
    *puVar1 = 10;
    lVar6 = func_0x0001003b3bd0(param_1);
    plVar2[7] = lVar6;
    *(undefined1 *)(plVar2 + 8) = param_3;
    lVar6 = func_0x0001015f0e20(param_2);
    uVar10 = (ulonglong)*puVar1;
    uVar7 = uVar10 + lVar6;
    uVar8 = uVar7;
    if (0x204 < uVar7) {
      uVar8 = 0x204;
    }
    lVar9 = 0x204 - uVar10;
    if (uVar7 < 0x205) {
      lVar9 = lVar6;
    }
    if (((uint)uVar8 & 0xffff) != (uint)uVar8) {
      abort();
      pcVar3 = (code *)swi(3);
      uVar7 = (*pcVar3)();
      return uVar7;
    }
    *puVar1 = (ushort)uVar8;
    func_0x0001015f0de4((longlong)plVar2 + uVar10 + 0x37,param_2,lVar9);
    lVar6 = *plVar2;
    if ((*(char *)(lVar6 + 0x1764) != '\0') && (cVar4 = must_journal(), cVar4 != '\0')) {
      lStack_28 = 0;
      uStack_20 = 0;
      uStack_18 = 0;
      bVar5 = FUN_101609c30(lVar6,puVar1,&lStack_28);
      if (bVar5 != 0) {
        func_0x00010010e9f0(1,lStack_28,uStack_20);
      }
      if (lStack_28 != 0) {
        uStack_20 = 0;
        func_0x0001003afc60();
      }
      return (ulonglong)bVar5;
    }
    uVar7 = FUN_101609c30(lVar6,puVar1,0);
  }
  return uVar7;
}

