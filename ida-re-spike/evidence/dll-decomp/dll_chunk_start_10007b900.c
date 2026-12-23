// requested: chunk_start
// resolved: chunk_start @ 10007b900


ulonglong chunk_start(undefined8 param_1)

{
  longlong *plVar1;
  longlong lVar2;
  char cVar3;
  ulonglong *puVar4;
  longlong lVar5;
  ulonglong uVar6;
  ulonglong uVar7;
  
                    /* 0x7b900  172  chunk_start */
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  lVar2 = *(longlong *)(*plVar1 + 0x668);
  puVar4 = (ulonglong *)rangeset_t_find_range(lVar2 + 0x380,param_1);
  if (puVar4 == (ulonglong *)0x0) {
    lVar2 = *(longlong *)(lVar2 + 0x318);
    lVar5 = FUN_100428410(lVar2,param_1);
    if (lVar5 == 0) {
      uVar7 = 0xffffffffffffffff;
      goto code_r0x00010007b965;
    }
    puVar4 = *(ulonglong **)(lVar2 + 0x38);
  }
  uVar7 = *puVar4;
code_r0x00010007b965:
  cVar3 = func_0x0001000c07f0(plVar1);
  if (cVar3 != '\0') {
    uVar6 = FUN_1000bef00(plVar1,param_1);
    if ((uVar6 != 0xffffffffffffffff) && (uVar7 < uVar6)) {
      return uVar6;
    }
    if (uVar7 == 0xffffffffffffffff) {
      return uVar6;
    }
  }
  return uVar7;
}

