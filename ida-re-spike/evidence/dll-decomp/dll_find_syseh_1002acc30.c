// requested: find_syseh
// resolved: find_syseh @ 1002acc30


ulonglong find_syseh(ulonglong param_1)

{
  longlong *plVar1;
  longlong lVar2;
  ulonglong *puVar3;
  ulonglong uVar4;
  ulonglong uVar5;
  
                    /* 0x2acc30  469  find_syseh */
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  lVar2 = *(longlong *)(*plVar1 + 0x710);
  puVar3 = (ulonglong *)FUN_1002a8570(lVar2,param_1);
  if (puVar3 != (ulonglong *)(*(longlong *)(lVar2 + 0x18) * 0x10 + *(longlong *)(lVar2 + 0x10))) {
    if ((param_1 != 0xffffffffffffffff) && ((*(byte *)(plVar1[2] + 0xc) & 8) != 0)) {
      param_1 = param_1 & 0xfffffffffffffffe;
    }
    if (*puVar3 <= param_1) {
      uVar5 = puVar3[1];
      uVar4 = *puVar3;
      goto code_r0x0001002acc9c;
    }
  }
  uVar5 = 0;
  uVar4 = 0;
code_r0x0001002acc9c:
  if (uVar5 <= uVar4) {
    uVar4 = 0xffffffffffffffff;
  }
  return uVar4;
}

