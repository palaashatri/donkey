// requested: get_source_linnum
// resolved: get_source_linnum @ 10007c9a0


longlong get_source_linnum(ulonglong param_1)

{
  char cVar1;
  undefined8 *puVar2;
  longlong *plVar3;
  uint uVar4;
  int iVar5;
  longlong *plVar6;
  longlong lVar7;
  longlong *plVar8;
  longlong lStackX_8;
  
                    /* 0x7c9a0  784  get_source_linnum */
  puVar2 = *(undefined8 **)(lRam0000000101fddb40 + 0x668);
  plVar3 = (longlong *)puVar2[0x9d];
  plVar6 = (longlong *)plVar3[1];
  cVar1 = *(char *)((longlong)plVar6 + 0x19);
  plVar8 = plVar3;
  while (cVar1 == '\0') {
    if ((ulonglong)plVar6[4] < param_1) {
      plVar6 = plVar6 + 2;
    }
    else {
      plVar8 = plVar6;
    }
    plVar6 = (longlong *)*plVar6;
    cVar1 = *(char *)((longlong)plVar6 + 0x19);
  }
  if (((*(char *)((longlong)plVar8 + 0x19) == '\0') && ((ulonglong)plVar8[4] <= param_1)) &&
     (plVar8 != plVar3)) {
    uVar4 = *(uint *)(plVar8 + 5);
  }
  else {
    uVar4 = 0;
  }
  if ((uVar4 & 1) != 0) {
    if (param_1 != 0xffffffffffffffff) {
      lVar7 = FUN_1001da070(*puVar2,0x1d);
      param_1 = lVar7 + param_1;
      if ((*(int *)(puVar2[3] + 0x18) == 4) &&
         ((iVar5 = (int)(param_1 >> 0x20), iVar5 == -1 || (iVar5 == 1)))) {
        param_1 = param_1 & *(ulonglong *)(puVar2[3] + 0x10);
      }
    }
    lVar7 = netnode_supval(param_1,9,&lStackX_8,8,0x41);
    if (0 < lVar7) {
      return lStackX_8 + -1;
    }
  }
  return -1;
}

