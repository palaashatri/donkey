// requested: select_parser_by_name
// resolved: select_parser_by_name @ 1002b44f0


ulonglong select_parser_by_name(char *param_1)

{
  longlong lVar1;
  undefined8 uVar2;
  undefined8 uVar3;
  int iVar4;
  ulonglong uVar5;
  ulonglong uVar6;
  longlong *plVar7;
  longlong lVar8;
  
                    /* 0x2b44f0  1596  select_parser_by_name */
  uVar3 = *(undefined8 *)(lRam0000000101fddb40 + 0x740);
  lVar8 = 0;
  if ((param_1 == (char *)0x0) || (*param_1 == '\0')) {
    uVar5 = FUN_1002b3890(uVar3,0,1);
  }
  else {
    lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x740);
    uVar2 = *(undefined8 *)(lVar1 + 8);
    qmutex_lock(uVar2);
    uVar6 = 0;
    uVar5 = *(ulonglong *)(lVar1 + 0x20);
    if (uVar5 != 0) {
      plVar7 = *(longlong **)(lVar1 + 0x18);
      do {
        lVar1 = *plVar7;
        if ((lVar1 != 0) &&
           (iVar4 = func_0x0001015f0e32(*(undefined8 *)(lVar1 + 0x10),param_1), iVar4 == 0)) {
          *(int *)(lVar1 + 0xc) = *(int *)(lVar1 + 0xc) + 1;
          lVar8 = lVar1;
          break;
        }
        uVar6 = uVar6 + 1;
        plVar7 = plVar7 + 1;
      } while (uVar6 < uVar5);
    }
    uVar5 = qmutex_unlock(uVar2);
    if (lVar8 == 0) {
      uVar5 = uVar5 & 0xffffffffffffff00;
    }
    else {
      uVar5 = FUN_1002b3890(uVar3,lVar8,1);
      *(int *)(lVar8 + 0xc) = *(int *)(lVar8 + 0xc) + -1;
    }
  }
  return uVar5;
}

