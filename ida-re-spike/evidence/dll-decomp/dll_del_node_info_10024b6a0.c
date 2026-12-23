// requested: del_node_info
// resolved: del_node_info @ 10024b6a0


/* WARNING: Removing unreachable block (ram,0x00010036eaa7) */
/* WARNING: Removing unreachable block (ram,0x00010036eab3) */
/* WARNING: Removing unreachable block (ram,0x00010036eadf) */
/* WARNING: Removing unreachable block (ram,0x00010036eaf0) */

ulonglong del_node_info(undefined8 param_1,uint param_2)

{
  longlong *plVar1;
  code *pcVar2;
  char cVar3;
  ushort uVar4;
  longlong lVar5;
  longlong lVar6;
  undefined8 uVar7;
  ulonglong uVar8;
  uint uVar9;
  longlong alStack_48 [3];
  undefined *puStack_30;
  
                    /* 0x24b6a0  294  del_node_info */
  puStack_30 = &UNK_10024b6be;
  lVar5 = FUN_10006ac40(*(undefined8 *)(lRam0000000101fddb40 + 0x668));
  if ((param_2 == 0) || (0xffff < (uint)(0xffffffff / (ulonglong)param_2))) {
    uVar8 = (ulonglong)(param_2 << 0x10);
  }
  else {
    uVar8 = 0xffffffffffffffff;
  }
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x6a8);
  if (lVar5 == -1) {
    uVar8 = 0;
  }
  else {
    uVar9 = 0;
    while( true ) {
      *(undefined2 *)((longlong)plVar1 + 0x35) = 10;
      lVar6 = func_0x0001003b3bd0(lVar5);
      plVar1[7] = lVar6;
      *(undefined1 *)(plVar1 + 8) = 0x67;
      uVar4 = *(ushort *)((longlong)plVar1 + 0x35) + 8;
      if ((uint)uVar4 != *(ushort *)((longlong)plVar1 + 0x35) + 8) {
        abort();
        pcVar2 = (code *)swi(3);
        uVar8 = (*pcVar2)();
        return uVar8;
      }
      *(ushort *)((longlong)plVar1 + 0x35) = uVar4;
      uVar7 = func_0x0001003b3bd0(uVar8);
      *(undefined8 *)((longlong)plVar1 + 0x41) = uVar7;
      lVar6 = *plVar1;
      if ((*(char *)(lVar6 + 0x1764) == '\0') || (cVar3 = must_journal(), cVar3 == '\0')) {
        cVar3 = FUN_101609c30(lVar6,(longlong)plVar1 + 0x35,0);
      }
      else {
        alStack_48[0] = 0;
        alStack_48[1] = 0;
        alStack_48[2] = 0;
        cVar3 = FUN_101609c30(lVar6,(longlong)plVar1 + 0x35,alStack_48);
        if (cVar3 != '\0') {
          func_0x00010010e9f0(1,alStack_48[0]);
        }
        if (alStack_48[0] != 0) {
          alStack_48[1] = 0;
          func_0x0001003afc60();
        }
      }
      if (cVar3 == '\0') break;
      uVar9 = uVar9 + 1;
      uVar8 = uVar8 + 1;
    }
    uVar8 = (ulonglong)uVar9;
  }
  return uVar8;
}

