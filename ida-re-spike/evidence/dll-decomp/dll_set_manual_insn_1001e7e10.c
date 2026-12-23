// requested: set_manual_insn
// resolved: set_manual_insn @ 1001e7e10


/* WARNING: Removing unreachable block (ram,0x00010036eaa7) */
/* WARNING: Removing unreachable block (ram,0x00010036eab3) */
/* WARNING: Removing unreachable block (ram,0x00010036eadf) */
/* WARNING: Removing unreachable block (ram,0x00010036eaf0) */

ulonglong set_manual_insn(undefined8 param_1,char *param_2)

{
  longlong *plVar1;
  code *pcVar2;
  char cVar3;
  ushort uVar4;
  ulonglong in_RAX;
  longlong lVar5;
  longlong lVar6;
  undefined8 uVar7;
  ulonglong uVar8;
  longlong lVar9;
  uint uVar10;
  longlong lStack_48;
  undefined *puStack_40;
  undefined8 uStack_38;
  
                    /* 0x1e7e10  1654  set_manual_insn */
  if (param_2 != (char *)0x0) {
    if (*param_2 == '\0') {
      puStack_40 = &UNK_1001e7e33;
      in_RAX = func_0x00010007c440();
      if ((in_RAX & 0x20) != 0) {
        puStack_40 = &UNK_1001e7e44;
        func_0x00010007b9a0(param_1,0x20);
        puStack_40 = &UNK_1001e7e4c;
        lVar5 = ea2node(param_1);
        plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x6a8);
        if (lVar5 == -1) {
          uVar8 = 0;
        }
        else {
          uVar10 = 0;
          lVar9 = 0x2000;
          while( true ) {
            *(undefined2 *)((longlong)plVar1 + 0x35) = 10;
            lVar6 = func_0x0001003b3bd0(lVar5);
            plVar1[7] = lVar6;
            *(undefined1 *)(plVar1 + 8) = 0x53;
            uVar4 = *(ushort *)((longlong)plVar1 + 0x35) + 8;
            if ((uint)uVar4 != *(ushort *)((longlong)plVar1 + 0x35) + 8) {
              abort();
              pcVar2 = (code *)swi(3);
              uVar8 = (*pcVar2)();
              return uVar8;
            }
            *(ushort *)((longlong)plVar1 + 0x35) = uVar4;
            uVar7 = func_0x0001003b3bd0(lVar9);
            *(undefined8 *)((longlong)plVar1 + 0x41) = uVar7;
            lVar6 = *plVar1;
            if ((*(char *)(lVar6 + 0x1764) == '\0') || (cVar3 = must_journal(), cVar3 == '\0')) {
              cVar3 = FUN_101609c30(lVar6,(longlong)plVar1 + 0x35,0);
            }
            else {
              lStack_48 = 0;
              puStack_40 = (undefined *)0x0;
              uStack_38 = 0;
              cVar3 = FUN_101609c30(lVar6,(longlong)plVar1 + 0x35,&lStack_48);
              if (cVar3 != '\0') {
                func_0x00010010e9f0(1,lStack_48);
              }
              if (lStack_48 != 0) {
                puStack_40 = (undefined *)0x0;
                func_0x0001003afc60();
              }
            }
            if (cVar3 == '\0') break;
            uVar10 = uVar10 + 1;
            lVar9 = lVar9 + 1;
          }
          uVar8 = (ulonglong)uVar10;
        }
        return uVar8;
      }
    }
    else {
      puStack_40 = &UNK_1001e7e78;
      func_0x00010007e680(param_1,0x20);
      puStack_40 = &UNK_1001e7e80;
      lVar5 = func_0x0001015f0e20(param_2);
      puStack_40 = &UNK_1001e7e8b;
      uVar7 = ea2node(param_1);
      puStack_40 = &UNK_1001e7ea8;
      in_RAX = netnode_setblob(uVar7,param_2,lVar5 + 1,0x2000);
    }
  }
  return in_RAX;
}

