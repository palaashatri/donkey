// requested: next_visea
// resolved: next_visea @ 10007dbc0


ulonglong next_visea(ulonglong param_1)

{
  longlong *plVar1;
  undefined8 *puVar2;
  char cVar3;
  byte bVar4;
  longlong lVar5;
  ulonglong uVar6;
  longlong *plVar7;
  longlong *plVar8;
  ulonglong uVar9;
  
                    /* 0x7dbc0  1236  next_visea */
  puVar2 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  if (puVar2[0xa4] == param_1) {
    return puVar2[0xa5];
  }
  puVar2[0xa4] = param_1;
  do {
    lVar5 = FUN_10006fcd0(puVar2,param_1);
    if (lVar5 == 0) {
      cVar3 = FUN_1001da070(*puVar2,9);
      if ((cVar3 != '\0') && (cVar3 = is_spec_ea(param_1), cVar3 != '\0')) {
        bVar4 = FUN_1001da070(*puVar2,9);
        param_1 = param_1 + ((ulonglong)bVar4 - 1);
      }
      uVar9 = FUN_100073bc0(puVar2,param_1);
code_r0x000100074162:
      param_1 = uVar9;
    }
    else {
      param_1 = *(ulonglong *)(lVar5 + 8);
      cVar3 = FUN_1000bfd10(puVar2,param_1);
      if ((cVar3 == '\0') && (lVar5 = rangeset_t_find_range(puVar2 + 0x66,param_1), lVar5 == 0)) {
        uVar9 = 0xffffffffffffffff;
        cVar3 = func_0x0001000c07f0(puVar2);
        if ((cVar3 != '\0') && (uVar9 = FUN_1000bf150(puVar2,param_1), uVar9 == param_1 + 1))
        goto code_r0x000100074162;
        uVar6 = rangeset_t_next_addr(puVar2 + 0x66,param_1);
        param_1 = uVar9;
        if (uVar6 < uVar9) {
          param_1 = uVar6;
        }
      }
    }
    if ((param_1 == 0xffffffffffffffff) || (uVar9 = getinf(0x2d), (uVar9 & 0x20) != 0)) {
code_r0x0001000741d3:
      puVar2[0xa5] = param_1;
      return param_1;
    }
    plVar1 = *(longlong **)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x4e8);
    plVar7 = (longlong *)plVar1[1];
    cVar3 = *(char *)((longlong)plVar7 + 0x19);
    plVar8 = plVar1;
    while (cVar3 == '\0') {
      if ((ulonglong)plVar7[4] < param_1) {
        plVar7 = plVar7 + 2;
      }
      else {
        plVar8 = plVar7;
      }
      plVar7 = (longlong *)*plVar7;
      cVar3 = *(char *)((longlong)plVar7 + 0x19);
    }
    if ((((*(char *)((longlong)plVar8 + 0x19) != '\0') || (param_1 < (ulonglong)plVar8[4])) ||
        (plVar8 == plVar1)) || ((*(byte *)(plVar8 + 5) & 0x10) == 0)) goto code_r0x0001000741d3;
  } while( true );
}

