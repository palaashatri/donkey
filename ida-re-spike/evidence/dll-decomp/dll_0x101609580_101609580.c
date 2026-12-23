// requested: 0x101609580
// resolved: FUN_101609580 @ 101609580


longlong FUN_101609580(longlong param_1)

{
  char *pcVar1;
  code *pcVar2;
  char cVar3;
  longlong lVar4;
  int iVar5;
  int *piVar6;
  
  pcVar1 = (char *)(param_1 + 0x16ac);
  if (*pcVar1 == '\0') {
    return 0;
  }
  *pcVar1 = '\0';
  if (((*(longlong *)(param_1 + 8) != 0) && (*(int *)(param_1 + 0x18) != 0)) &&
     (0 < *(short *)(param_1 + 0x662))) {
    lVar4 = FUN_101607990();
    piVar6 = (int *)**(undefined8 **)(lVar4 + 8);
    if ((*piVar6 != 0) && (*(int *)(lVar4 + 0x18) != (int)(short)piVar6[1])) {
      iVar5 = *(int *)(lVar4 + 0x18) + 1;
      FUN_101607780(lVar4,iVar5,0);
      if (iVar5 != 0) {
        piVar6 = (int *)((longlong)piVar6 + (longlong)iVar5 * 6);
      }
      if (*piVar6 == 0) {
        FUN_101606630();
        pcVar2 = (code *)swi(3);
        lVar4 = (*pcVar2)();
        return lVar4;
      }
      FUN_1016077d0(param_1);
      FUN_1016095a0(param_1,0xffffffff);
      *(undefined1 *)(param_1 + 0x107c) = 1;
      param_1 = param_1 + 0xa70;
      goto code_r0x000101609561;
    }
    cVar3 = FUN_101609770(param_1,1);
    *(undefined1 *)(param_1 + 0x107c) = 1;
    if (cVar3 != '\0') {
      param_1 = param_1 + 0xa70;
      goto code_r0x000101609561;
    }
  }
  param_1 = 0;
code_r0x000101609561:
  *pcVar1 = '\x01';
  return param_1;
}

