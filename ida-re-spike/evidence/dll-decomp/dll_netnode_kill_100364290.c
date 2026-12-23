// requested: netnode_kill
// resolved: netnode_kill @ 100364290


void netnode_kill(longlong *param_1)

{
  longlong *plVar1;
  longlong lVar2;
  bool bVar3;
  char cVar4;
  int iVar5;
  char *pcVar6;
  longlong lVar7;
  undefined8 uVar8;
  longlong lStack_58;
  undefined8 uStack_50;
  char cStack_48;
  char *pcStack_40;
  longlong lStack_38;
  undefined8 uStack_30;
  
                    /* 0x364290  1185  netnode_kill */
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x6a8);
  lVar2 = *param_1;
  if (lVar2 != -1) {
    lStack_58 = 0;
    pcVar6 = (char *)FUN_10036f440(plVar1,lVar2,&lStack_58,1,0);
    if (0 < lStack_58) {
      if ((lStack_58 == 9) && (*pcVar6 == '\0')) {
        bVar3 = true;
        uStack_50 = *(undefined8 *)pcVar6;
        cStack_48 = pcVar6[8];
        FUN_100365db0(*plVar1,pcVar6);
        pcVar6 = (char *)&uStack_50;
      }
      else {
        bVar3 = false;
      }
      *(short *)((longlong)plVar1 + 0x443) = (short)lStack_58 + 1;
      func_0x0001015f0de4((longlong)plVar1 + 0x446,pcVar6,(longlong)(int)lStack_58);
      cVar4 = FUN_100367e10(*plVar1,(longlong)plVar1 + 0x442);
      if (((cVar4 == '\0') && (!bVar3)) && (pcVar6[lStack_58 + -1] == '\0')) {
        *(short *)((longlong)plVar1 + 0x443) = *(short *)((longlong)plVar1 + 0x443) + -1;
        FUN_100367e10(*plVar1,(longlong)plVar1 + 0x442);
      }
    }
    *(undefined2 *)((longlong)plVar1 + 0x35) = 9;
    lVar7 = func_0x0001003b3bd0(lVar2);
    plVar1[7] = lVar7;
    lVar7 = *plVar1;
    if ((*(char *)(lVar7 + 0x1764) == '\0') || (cVar4 = must_journal(), cVar4 == '\0')) {
      FUN_10160b930(lVar7,(longlong)plVar1 + 0x35,0);
    }
    else {
      uVar8 = get_undo_param(1);
      *(undefined8 *)(lVar7 + 0x38) = uVar8;
      pcStack_40 = (char *)0x0;
      lStack_38 = 0;
      uStack_30 = 0;
      iVar5 = FUN_10160b930(lVar7,(longlong)plVar1 + 0x35,&pcStack_40);
      if (iVar5 != 0) {
        if ((lStack_38 == 0) || (*pcStack_40 != '\x05')) {
          func_0x00010010e9f0(1);
        }
        else {
          reset_undo();
        }
      }
      if (pcStack_40 != (char *)0x0) {
        lStack_38 = 0;
        func_0x0001003afc60();
      }
    }
    if (lVar2 == *(longlong *)(*plVar1 + 0x1710)) {
      FUN_100365d80();
    }
    *param_1 = -1;
  }
  return;
}

