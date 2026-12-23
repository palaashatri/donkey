// requested: til_add_macro
// resolved: til_add_macro @ 100285ca0


void til_add_macro(longlong param_1,longlong param_2,longlong param_3,undefined1 param_4,
                  undefined1 param_5)

{
  undefined8 uVar1;
  longlong lVar2;
  longlong lVar3;
  ulonglong uVar4;
  
                    /* 0x285ca0  1773  til_add_macro */
  if (((param_1 != 0) && (param_2 != 0)) && (param_3 != 0)) {
    uVar1 = *(undefined8 *)(param_1 + 0x48);
    lVar2 = func_0x0001015f0e20(param_3);
    lVar3 = func_0x0001015f0e20(param_2);
    uVar4 = lVar2 + lVar3 + 4;
    FUN_10027dfa0(**(undefined8 **)(lRam0000000101fddb40 + 0x668),uVar1,uVar4 & 0xffffffff);
    lVar2 = FUN_1002781a0(uVar1,uVar4);
    lVar3 = qstpncpy(lVar2,param_2,uVar4);
    *(undefined1 *)(lVar3 + 2) = param_5;
    *(undefined1 *)(lVar3 + 1) = param_4;
    qstpncpy(lVar3 + 3,param_3,(uVar4 + lVar2) - (lVar3 + 3));
    *(uint *)(param_1 + 0x20) = *(uint *)(param_1 + 0x20) | 0x40;
  }
  return;
}

