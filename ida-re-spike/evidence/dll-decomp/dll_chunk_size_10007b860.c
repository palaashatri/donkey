// requested: chunk_size
// resolved: chunk_size @ 10007b860


ulonglong chunk_size(undefined8 param_1)

{
  longlong *plVar1;
  longlong lVar2;
  char cVar3;
  longlong *plVar4;
  longlong lVar5;
  ulonglong uVar6;
  ulonglong uVar7;
  
                    /* 0x7b860  171  chunk_size */
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  lVar2 = *(longlong *)(*plVar1 + 0x668);
  plVar4 = (longlong *)rangeset_t_find_range(lVar2 + 0x380,param_1);
  if (plVar4 == (longlong *)0x0) {
    lVar2 = *(longlong *)(lVar2 + 0x318);
    lVar5 = FUN_100428410(lVar2,param_1);
    if (lVar5 == 0) {
      uVar7 = 0;
      goto code_r0x00010007b8c4;
    }
    plVar4 = *(longlong **)(lVar2 + 0x38);
  }
  uVar7 = plVar4[1] - *plVar4;
code_r0x00010007b8c4:
  cVar3 = func_0x0001000c07f0(plVar1);
  if (cVar3 != '\0') {
    uVar6 = FUN_1000beea0(plVar1,param_1);
    if ((uVar6 != 0) && (uVar6 < uVar7)) {
      return uVar6;
    }
    if (uVar7 == 0) {
      return uVar6;
    }
  }
  return uVar7;
}

