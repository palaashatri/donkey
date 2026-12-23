// requested: parse_decls_with_parser_ext
// resolved: parse_decls_with_parser_ext @ 1002b43f0


undefined8
parse_decls_with_parser_ext
          (longlong param_1,undefined8 param_2,undefined8 param_3,undefined4 param_4)

{
  longlong lVar1;
  ulonglong uVar2;
  int iVar3;
  undefined8 uVar4;
  ulonglong uVar5;
  longlong *plVar6;
  longlong lVar7;
  
                    /* 0x2b43f0  1276  parse_decls_with_parser_ext */
  lVar7 = 0;
  if (param_1 != 0) {
    lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x740);
    uVar4 = *(undefined8 *)(lVar1 + 8);
    qmutex_lock(uVar4);
    uVar5 = 0;
    uVar2 = *(ulonglong *)(lVar1 + 0x20);
    if (uVar2 != 0) {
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
      } while (uVar5 < uVar2);
    }
    qmutex_unlock(uVar4);
  }
  if (lVar7 == 0) {
    uVar4 = 0xffffffff;
  }
  else {
    uVar4 = (**(code **)(lVar7 + 0x20))(param_2,param_3,param_4);
    *(int *)(lVar7 + 0xc) = *(int *)(lVar7 + 0xc) + -1;
  }
  return uVar4;
}

