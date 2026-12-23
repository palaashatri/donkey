// requested: get_func_num
// resolved: get_func_num @ 100223e20


ulonglong get_func_num(undefined8 param_1)

{
  longlong lVar1;
  ulonglong *puVar2;
  longlong *plVar3;
  ulonglong uVar4;
  ulonglong *puVar5;
  ulonglong uVar6;
  ulonglong *puVar7;
  
                    /* 0x223e20  638  get_func_num */
  plVar3 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  FUN_1002224b0(*(undefined8 *)(*plVar3 + 0x630));
  puVar5 = (ulonglong *)FUN_10013ab00(plVar3 + 0xb1,param_1);
  if (puVar5 != (ulonglong *)0x0) {
    if (((uint)puVar5[2] >> 0xf & 1) == 0) goto FUN_10021b530;
    puVar5 = (ulonglong *)FUN_10013ab00(plVar3 + 0xb1,puVar5[3]);
  }
  if (puVar5 == (ulonglong *)0x0) {
    return 0xffffffff;
  }
FUN_10021b530:
  lVar1 = *(longlong *)(*(longlong *)(*plVar3 + 0x630) + 0x20);
  puVar2 = *(ulonglong **)(*(longlong *)(*plVar3 + 0x630) + 0x18);
  puVar7 = puVar2;
  uVar6 = lVar1 * 0x10 >> 4;
  while (uVar4 = uVar6, 0 < (longlong)uVar4) {
    uVar6 = uVar4 >> 1;
    if (puVar7[uVar6 * 2] < *puVar5) {
      puVar7 = puVar7 + uVar6 * 2 + 2;
      uVar6 = uVar4 + (-1 - uVar6);
    }
  }
  if ((puVar7 == puVar2 + lVar1 * 2) || (*puVar7 != *puVar5)) {
    return 0xffffffff;
  }
  return (longlong)puVar7 - (longlong)puVar2 >> 4 & 0xffffffff;
}

