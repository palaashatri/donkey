// requested: select_parser_by_srclang
// resolved: select_parser_by_srclang @ 1002b4510


undefined8 select_parser_by_srclang(uint param_1)

{
  longlong lVar1;
  longlong lVar2;
  char cVar3;
  undefined8 uVar4;
  longlong *plVar5;
  longlong lVar6;
  ulonglong uVar7;
  
                    /* 0x2b4510  1597  select_parser_by_srclang */
  lVar6 = 0;
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x740);
  uVar4 = *(undefined8 *)(lVar1 + 8);
  qmutex_lock(uVar4);
  uVar7 = 0;
  if (*(ulonglong *)(lVar1 + 0x20) != 0) {
    plVar5 = *(longlong **)(lVar1 + 0x18);
    do {
      lVar2 = *plVar5;
      if ((lVar2 != 0) && ((*(uint *)(lVar2 + 0x18) & param_1) == param_1)) {
        *(int *)(lVar2 + 0xc) = *(int *)(lVar2 + 0xc) + 1;
        lVar6 = lVar2;
        break;
      }
      uVar7 = uVar7 + 1;
      plVar5 = plVar5 + 1;
    } while (uVar7 < *(ulonglong *)(lVar1 + 0x20));
  }
  qmutex_unlock(uVar4);
  if ((lVar6 == 0) || (cVar3 = FUN_1002b3890(lVar1,lVar6,1), cVar3 == '\0')) {
    uVar4 = 0;
  }
  else {
    uVar4 = 1;
  }
  if (lVar6 != 0) {
    *(int *)(lVar6 + 0xc) = *(int *)(lVar6 + 0xc) + -1;
  }
  return uVar4;
}

