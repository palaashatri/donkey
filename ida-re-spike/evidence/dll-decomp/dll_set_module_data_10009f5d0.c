// requested: set_module_data
// resolved: set_module_data @ 10009f5d0


longlong set_module_data(int *param_1,longlong param_2)

{
  ulonglong uVar1;
  ulonglong *puVar2;
  longlong *plVar3;
  undefined1 *puVar4;
  code *pcVar5;
  undefined8 uVar6;
  ulonglong uVar7;
  longlong lVar8;
  ulonglong uVar9;
  undefined1 auStack_18 [16];
  
  uVar6 = uRam0000000101fddb50;
  lVar8 = lRam0000000101fddb40;
  if ((param_1 == (int *)0x0) && (param_2 == 0)) {
    if (under_debugger == '\0') {
      interr(0xa62);
      pcVar5 = (code *)swi(3);
      lVar8 = (*pcVar5)();
      return lVar8;
    }
    pcVar5 = (code *)swi(3);
    lVar8 = (*pcVar5)();
    return lVar8;
  }
  uVar9 = (ulonglong)*param_1;
  if (uVar9 == 0) {
    qmutex_lock(uRam0000000101fddb50);
    iRam0000000101fddb4c = iRam0000000101fddb4c + 1;
    uVar9 = (ulonglong)iRam0000000101fddb4c;
    *param_1 = iRam0000000101fddb4c;
    qmutex_unlock(uVar6);
  }
  puVar2 = (ulonglong *)(lVar8 + 0xa0);
  uVar7 = *(ulonglong *)(lVar8 + 0xa8);
  if (uVar7 <= uVar9) {
    uVar1 = uVar9 + 1;
    if (uVar7 <= uVar1) {
      if (uVar1 <= uVar7) goto code_r0x00010009f183;
      puVar4 = (undefined1 *)*puVar2;
      if ((auStack_18 < puVar4) || (puVar4 + *(longlong *)(lVar8 + 0xb0) * 8 <= auStack_18)) {
        if (*(ulonglong *)(lVar8 + 0xb0) < uVar1) {
          uVar7 = qvector_reserve(puVar2,puVar4,uVar1,8);
          *puVar2 = uVar7;
        }
        for (uVar7 = *(ulonglong *)(lVar8 + 0xa8); uVar7 < uVar1; uVar7 = uVar7 + 1) {
          *(undefined8 *)(*puVar2 + uVar7 * 8) = 0;
        }
      }
      else {
        if (*(ulonglong *)(lVar8 + 0xb0) < uVar1) {
          uVar7 = qvector_reserve(puVar2,puVar4,uVar1,8);
          *puVar2 = uVar7;
        }
        for (uVar7 = *(ulonglong *)(lVar8 + 0xa8); uVar7 < uVar1; uVar7 = uVar7 + 1) {
          *(undefined8 *)(*puVar2 + uVar7 * 8) = 0;
        }
      }
    }
    *(ulonglong *)(lVar8 + 0xa8) = uVar1;
  }
code_r0x00010009f183:
  plVar3 = (longlong *)(*(longlong *)(lVar8 + 0xa0) + uVar9 * 8);
  if (*plVar3 == 0) {
    *plVar3 = param_2;
    return param_2;
  }
  if (under_debugger == '\0') {
    interr(0x71b);
    pcVar5 = (code *)swi(3);
    lVar8 = (*pcVar5)();
    return lVar8;
  }
  pcVar5 = (code *)swi(3);
  lVar8 = (*pcVar5)();
  return lVar8;
}

