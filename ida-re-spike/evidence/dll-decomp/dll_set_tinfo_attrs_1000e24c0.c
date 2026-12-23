// requested: set_tinfo_attrs
// resolved: set_tinfo_attrs @ 1000e24c0


undefined8 set_tinfo_attrs(ulonglong *param_1,undefined8 *param_2)

{
  undefined8 uVar1;
  undefined8 uVar2;
  undefined8 uVar3;
  longlong *plVar4;
  char cVar5;
  longlong lVar6;
  undefined8 *puVar7;
  
                    /* 0xe24c0  1695  set_tinfo_attrs */
  plVar4 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  if ((char)*param_1 == '\0') {
    return 0;
  }
  if (param_2 == (undefined8 *)0x0) {
    if (*param_1 < 0x100) {
      return 1;
    }
    lVar6 = FUN_1000d2390(*(undefined8 *)(*plVar4 + 0x700));
    if ((*(longlong *)(lVar6 + 0x20) != 0) && ((*(byte *)(lVar6 + 0x44) & 0x70) != 0x70)) {
      return 0;
    }
    if (*(longlong *)(lVar6 + 0x28) == 0) {
      return 1;
    }
    lVar6 = FUN_1000cd900(*plVar4,param_1,1);
  }
  else {
    cVar5 = FUN_1000c8830(param_2);
    if (cVar5 == '\0') {
      return 0;
    }
    lVar6 = FUN_1000cd900(*plVar4,param_1,1);
    if (param_2[1] != 0) {
      puVar7 = *(undefined8 **)(lVar6 + 0x28);
      if (puVar7 == (undefined8 *)0x0) {
        puVar7 = (undefined8 *)qalloc_or_throw(0x18);
        if (puVar7 == (undefined8 *)0x0) {
          puVar7 = (undefined8 *)0x0;
        }
        else {
          *puVar7 = 0;
          puVar7[1] = 0;
          puVar7[2] = 0;
        }
        *(undefined8 **)(lVar6 + 0x28) = puVar7;
      }
      uVar1 = *param_2;
      uVar2 = param_2[1];
      uVar3 = param_2[2];
      *param_2 = *puVar7;
      param_2[1] = puVar7[1];
      param_2[2] = puVar7[2];
      *puVar7 = uVar1;
      puVar7[1] = uVar2;
      puVar7[2] = uVar3;
      return 1;
    }
  }
  plVar4 = *(longlong **)(lVar6 + 0x28);
  if (plVar4 != (longlong *)0x0) {
    if (*plVar4 != 0) {
      FUN_1000d95a0(plVar4,0);
      qfree(*plVar4);
      *plVar4 = 0;
      plVar4[2] = 0;
    }
    qfree(plVar4);
  }
  *(undefined8 *)(lVar6 + 0x28) = 0;
  return 1;
}

