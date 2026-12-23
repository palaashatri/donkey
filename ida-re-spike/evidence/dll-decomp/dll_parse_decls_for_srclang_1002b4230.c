// requested: parse_decls_for_srclang
// resolved: parse_decls_for_srclang @ 1002b4230


undefined8 parse_decls_for_srclang(uint param_1,undefined8 param_2,undefined8 param_3,uint param_4)

{
  longlong lVar1;
  longlong lVar2;
  undefined8 uVar3;
  longlong *plVar4;
  longlong lVar5;
  ulonglong uVar6;
  
                    /* 0x2b4230  1274  parse_decls_for_srclang */
  lVar5 = 0;
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x740);
  uVar3 = *(undefined8 *)(lVar1 + 8);
  qmutex_lock(uVar3);
  uVar6 = 0;
  if (*(ulonglong *)(lVar1 + 0x20) != 0) {
    plVar4 = *(longlong **)(lVar1 + 0x18);
    do {
      lVar2 = *plVar4;
      if ((lVar2 != 0) && ((*(uint *)(lVar2 + 0x18) & param_1) == param_1)) {
        *(int *)(lVar2 + 0xc) = *(int *)(lVar2 + 0xc) + 1;
        lVar5 = lVar2;
        break;
      }
      uVar6 = uVar6 + 1;
      plVar4 = plVar4 + 1;
    } while (uVar6 < *(ulonglong *)(lVar1 + 0x20));
  }
  qmutex_unlock(uVar3);
  if (lVar5 == 0) {
    uVar3 = 0xffffffff;
  }
  else {
    uVar3 = (**(code **)(lVar5 + 0x20))(param_2,param_3,(param_4 & 0xff) << 6);
    *(int *)(lVar5 + 0xc) = *(int *)(lVar5 + 0xc) + -1;
  }
  return uVar3;
}

