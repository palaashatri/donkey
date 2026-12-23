// requested: sel2para
// resolved: sel2para @ 100084850


ulonglong sel2para(ulonglong param_1)

{
  longlong *plVar1;
  longlong lVar2;
  ulonglong uVar3;
  ulonglong uVar4;
  ulonglong *puVar5;
  
                    /* 0x84850  1594  sel2para */
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  lVar2 = *(longlong *)(*plVar1 + 0x6c0);
  if (*(ulonglong *)(lVar2 + 8) == param_1) {
    return *(ulonglong *)(lVar2 + 0x10);
  }
  *(ulonglong *)(lVar2 + 8) = param_1;
  puVar5 = *(ulonglong **)(lVar2 + 0x18);
  uVar4 = *(longlong *)(lVar2 + 0x20) * 0x10 >> 4;
  while (uVar3 = uVar4, 0 < (longlong)uVar3) {
    uVar4 = uVar3 >> 1;
    if (puVar5[uVar4 * 2] < param_1) {
      puVar5 = puVar5 + uVar4 * 2 + 2;
      uVar4 = uVar3 + (-1 - uVar4);
    }
  }
  if ((puVar5 != *(ulonglong **)(lVar2 + 0x18) + *(longlong *)(lVar2 + 0x20) * 2) &&
     (*puVar5 == param_1)) {
    param_1 = puVar5[1];
  }
  *(ulonglong *)(lVar2 + 0x10) = param_1;
  if (param_1 != 0xffffffffffffffff) {
    param_1 = param_1 & *(ulonglong *)(plVar1[3] + 0x10) >> 4;
  }
  return param_1;
}

