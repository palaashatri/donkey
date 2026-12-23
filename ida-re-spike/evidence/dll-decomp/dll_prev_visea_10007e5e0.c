// requested: prev_visea
// resolved: prev_visea @ 10007e5e0


ulonglong prev_visea(ulonglong param_1)

{
  longlong *plVar1;
  undefined8 *puVar2;
  char cVar3;
  byte bVar4;
  ulonglong uVar5;
  ulonglong *puVar6;
  longlong *plVar7;
  longlong *plVar8;
  ulonglong uVar9;
  
                    /* 0x7e5e0  1307  prev_visea */
  puVar2 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  uVar9 = 0x100000000;
  if (*(int *)(puVar2[3] + 0x18) == 8) {
    uVar9 = 0xffffffffffffffff;
  }
  uVar5 = 0xffffffffffffffff;
  if (param_1 != uVar9) {
    uVar5 = param_1;
  }
  if (puVar2[0xa2] == uVar5) {
    return puVar2[0xa3];
  }
  puVar2[0xa2] = uVar5;
  while (uVar5 = FUN_100075170(puVar2,uVar5), uVar5 != 0xffffffffffffffff) {
    cVar3 = FUN_1001da070(*puVar2,9);
    if ((cVar3 != '\0') && (cVar3 = is_spec_ea(uVar5), cVar3 != '\0')) {
      bVar4 = FUN_1001da070(*puVar2,9);
      uVar5 = uVar5 & ~((ulonglong)bVar4 - 1);
    }
    puVar6 = (ulonglong *)FUN_10006fcd0(puVar2,uVar5);
    if (puVar6 != (ulonglong *)0x0) {
      uVar5 = *puVar6;
    }
    uVar9 = getinf(0x2d);
    if ((uVar9 & 0x20) != 0) break;
    plVar1 = *(longlong **)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x4e8);
    plVar7 = (longlong *)plVar1[1];
    cVar3 = *(char *)((longlong)plVar7 + 0x19);
    plVar8 = plVar1;
    while (cVar3 == '\0') {
      if ((ulonglong)plVar7[4] < uVar5) {
        plVar7 = plVar7 + 2;
      }
      else {
        plVar8 = plVar7;
      }
      plVar7 = (longlong *)*plVar7;
      cVar3 = *(char *)((longlong)plVar7 + 0x19);
    }
    if ((((*(char *)((longlong)plVar8 + 0x19) != '\0') || (uVar5 < (ulonglong)plVar8[4])) ||
        (plVar8 == plVar1)) || ((*(byte *)(plVar8 + 5) & 0x10) == 0)) break;
  }
  puVar2[0xa3] = uVar5;
  return uVar5;
}

