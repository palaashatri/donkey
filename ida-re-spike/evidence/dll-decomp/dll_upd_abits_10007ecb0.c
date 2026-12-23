// requested: upd_abits
// resolved: upd_abits @ 10007ecb0


void upd_abits(ulonglong param_1,uint param_2,uint param_3)

{
  undefined8 *puVar1;
  undefined8 uVar2;
  undefined8 *puVar3;
  longlong *plVar4;
  ulonglong uVar5;
  char cVar6;
  uint uVar7;
  longlong *plVar8;
  longlong lVar9;
  longlong lVar10;
  int iVar11;
  longlong *plVar12;
  ulonglong uStackX_8;
  uint auStackX_10 [2];
  ulonglong auStackX_18 [2];
  
                    /* 0x7ecb0  1835  upd_abits */
  plVar4 = *(longlong **)(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x4e8);
  plVar8 = (longlong *)plVar4[1];
  cVar6 = *(char *)((longlong)plVar8 + 0x19);
  plVar12 = plVar4;
  while (cVar6 == '\0') {
    if ((ulonglong)plVar8[4] < param_1) {
      plVar8 = plVar8 + 2;
    }
    else {
      plVar12 = plVar8;
    }
    plVar8 = (longlong *)*plVar8;
    cVar6 = *(char *)((longlong)plVar8 + 0x19);
  }
  if (((*(char *)((longlong)plVar12 + 0x19) == '\0') && ((ulonglong)plVar12[4] <= param_1)) &&
     (plVar12 != plVar4)) {
    uVar7 = *(uint *)(plVar12 + 5);
  }
  else {
    uVar7 = 0;
  }
  auStackX_10[0] = ~param_2 & uVar7 | param_3;
  if (auStackX_10[0] == uVar7) {
    return;
  }
  puVar1 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  uStackX_8 = param_1;
  if (auStackX_10[0] == 0) {
    plVar4 = (longlong *)puVar1[0x9d];
    plVar8 = (longlong *)plVar4[1];
    cVar6 = *(char *)((longlong)plVar8 + 0x19);
    plVar12 = plVar4;
    while (cVar6 == '\0') {
      if ((ulonglong)plVar8[4] < param_1) {
        plVar8 = plVar8 + 2;
      }
      else {
        plVar12 = plVar8;
      }
      plVar8 = (longlong *)*plVar8;
      cVar6 = *(char *)((longlong)plVar8 + 0x19);
    }
    if (((*(char *)((longlong)plVar12 + 0x19) == '\0') && ((ulonglong)plVar12[4] <= param_1)) &&
       (plVar12 != plVar4)) {
      FUN_100061bb0(&uStackX_8,puVar1 + 0x9d,plVar12,0xd);
      FUN_100069500(*puVar1,param_1);
    }
  }
  else {
    cVar6 = FUN_100062490(puVar1 + 0x9d,&uStackX_8,auStackX_10,0xc);
    uVar5 = uStackX_8;
    if (cVar6 != '\0') {
      uVar2 = *puVar1;
      puVar3 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
      if (uStackX_8 != 0xffffffffffffffff) {
        lVar9 = FUN_1001da070(*puVar3,0x1d);
        lVar10 = puVar3[3];
        uStackX_8 = lVar9 + uVar5;
        if ((*(int *)(lVar10 + 0x18) == 4) &&
           ((iVar11 = (int)(uStackX_8 >> 0x20), iVar11 == -1 || (iVar11 == 1)))) {
          uStackX_8 = uStackX_8 & *(ulonglong *)(lVar10 + 0x10);
        }
      }
      auStackX_18[0] = uStackX_8;
      uStackX_8 = (ulonglong)auStackX_10[0];
      func_0x0001003639d0(auStackX_18,uVar2,8,&uStackX_8,8,0x41);
    }
  }
  cVar6 = FUN_1000bfd10(puVar1,param_1);
  if (((cVar6 != '\0') || (lVar10 = rangeset_t_find_range(puVar1 + 0x66,param_1), lVar10 != 0)) &&
     (pcRam0000000101fddab8 != (code *)0x0)) {
    (*pcRam0000000101fddab8)(param_1,1);
  }
  return;
}

