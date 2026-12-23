// requested: set_parser_option
// resolved: set_parser_option @ 1002b46a0


ulonglong set_parser_option(longlong param_1,undefined8 param_2,undefined8 param_3)

{
  longlong lVar1;
  undefined8 uVar2;
  int iVar3;
  ulonglong in_RAX;
  ulonglong uVar4;
  ulonglong uVar5;
  longlong *plVar6;
  longlong lVar7;
  
                    /* 0x2b46a0  1667  set_parser_option */
  lVar7 = 0;
  if (param_1 != 0) {
    lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x740);
    uVar2 = *(undefined8 *)(lVar1 + 8);
    qmutex_lock(uVar2);
    uVar5 = 0;
    uVar4 = *(ulonglong *)(lVar1 + 0x20);
    if (uVar4 != 0) {
      plVar6 = *(longlong **)(lVar1 + 0x18);
      do {
        lVar1 = *plVar6;
        if ((lVar1 != 0) &&
           (iVar3 = func_0x0001015f0e32(*(undefined8 *)(lVar1 + 0x10),param_1), iVar3 == 0)) {
          *(int *)(lVar1 + 0xc) = *(int *)(lVar1 + 0xc) + 1;
          lVar7 = lVar1;
          break;
        }
        uVar5 = uVar5 + 1;
        plVar6 = plVar6 + 1;
      } while (uVar5 < uVar4);
    }
    in_RAX = qmutex_unlock(uVar2);
  }
  if (lVar7 != 0) {
    in_RAX = 0;
    if (*(code **)(lVar7 + 0x48) != (code *)0x0) {
      uVar4 = (**(code **)(lVar7 + 0x48))(param_2,param_3);
      goto code_r0x0001002b474d;
    }
  }
  uVar4 = in_RAX & 0xffffffffffffff00;
code_r0x0001002b474d:
  if (lVar7 != 0) {
    *(int *)(lVar7 + 0xc) = *(int *)(lVar7 + 0xc) + -1;
  }
  return uVar4;
}

