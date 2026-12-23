// requested: set_parser_argv
// resolved: set_parser_argv @ 1002b45c0


undefined8 set_parser_argv(longlong param_1,undefined8 param_2)

{
  longlong lVar1;
  undefined8 uVar2;
  ulonglong uVar3;
  int iVar4;
  ulonglong uVar5;
  longlong *plVar6;
  longlong lVar7;
  undefined8 uVar8;
  
                    /* 0x2b45c0  1666  set_parser_argv */
  uVar8 = 0;
  lVar7 = 0;
  if (param_1 != 0) {
    lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x740);
    uVar2 = *(undefined8 *)(lVar1 + 8);
    qmutex_lock(uVar2);
    uVar5 = 0;
    uVar3 = *(ulonglong *)(lVar1 + 0x20);
    if (uVar3 != 0) {
      plVar6 = *(longlong **)(lVar1 + 0x18);
      do {
        lVar1 = *plVar6;
        if ((lVar1 != 0) &&
           (iVar4 = func_0x0001015f0e32(*(undefined8 *)(lVar1 + 0x10),param_1), iVar4 == 0)) {
          *(int *)(lVar1 + 0xc) = *(int *)(lVar1 + 0xc) + 1;
          lVar7 = lVar1;
          break;
        }
        uVar5 = uVar5 + 1;
        plVar6 = plVar6 + 1;
      } while (uVar5 < uVar3);
    }
    qmutex_unlock(uVar2);
  }
  if (lVar7 == 0) {
    uVar8 = 0xffffffff;
  }
  else if (*(code **)(lVar7 + 0x28) == (code *)0x0) {
    uVar8 = 0xfffffffe;
  }
  else {
    (**(code **)(lVar7 + 0x28))(param_2);
  }
  if (lVar7 != 0) {
    *(int *)(lVar7 + 0xc) = *(int *)(lVar7 + 0xc) + -1;
  }
  return uVar8;
}

