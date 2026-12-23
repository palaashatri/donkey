// requested: get_segm_para
// resolved: get_segm_para @ 1000844f0


ulonglong get_segm_para(longlong param_1)

{
  longlong *plVar1;
  longlong lVar2;
  ulonglong uVar3;
  ulonglong uVar4;
  ulonglong uVar5;
  ulonglong *puVar6;
  
                    /* 0x844f0  773  get_segm_para */
  if (param_1 == 0) {
    return 0;
  }
  uVar5 = *(ulonglong *)(param_1 + 0x30);
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  lVar2 = *(longlong *)(*plVar1 + 0x6c0);
  if (*(ulonglong *)(lVar2 + 8) == uVar5) {
    return *(ulonglong *)(lVar2 + 0x10);
  }
  *(ulonglong *)(lVar2 + 8) = uVar5;
  puVar6 = *(ulonglong **)(lVar2 + 0x18);
  uVar4 = *(longlong *)(lVar2 + 0x20) * 0x10 >> 4;
  while (uVar3 = uVar4, 0 < (longlong)uVar3) {
    uVar4 = uVar3 >> 1;
    if (puVar6[uVar4 * 2] < uVar5) {
      puVar6 = puVar6 + uVar4 * 2 + 2;
      uVar4 = uVar3 + (-1 - uVar4);
    }
  }
  if ((puVar6 != *(ulonglong **)(lVar2 + 0x18) + *(longlong *)(lVar2 + 0x20) * 2) &&
     (*puVar6 == uVar5)) {
    uVar5 = puVar6[1];
  }
  *(ulonglong *)(lVar2 + 0x10) = uVar5;
  if (uVar5 != 0xffffffffffffffff) {
    uVar5 = uVar5 & *(ulonglong *)(plVar1[3] + 0x10) >> 4;
  }
  return uVar5;
}

