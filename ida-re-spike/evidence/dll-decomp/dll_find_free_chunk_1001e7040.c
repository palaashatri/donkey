// requested: find_free_chunk
// resolved: find_free_chunk @ 1001e7040


ulonglong find_free_chunk(ulonglong param_1,ulonglong param_2,ulonglong param_3)

{
  ulonglong uVar1;
  longlong lVar2;
  char cVar3;
  ulonglong uVar4;
  longlong lVar5;
  longlong lVar6;
  ulonglong uVar7;
  bool bVar8;
  
                    /* 0x1e7040  447  find_free_chunk */
  uVar1 = param_3 + 1;
  lVar2 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  if ((param_3 & uVar1) != 0) {
    return 0xffffffffffffffff;
  }
  while( true ) {
    if (param_1 == 0xffffffffffffffff) {
      bVar8 = uVar1 == 0;
    }
    else if (uVar1 == 0xffffffffffffffff) {
      bVar8 = param_1 == 0;
    }
    else {
      bVar8 = uVar1 <= *(longlong *)(*(longlong *)(lVar2 + 0x18) + 0x10) - param_1;
    }
    if (!bVar8) break;
    uVar7 = (longlong)(int)(uint)param_3 + param_1 &
            *(ulonglong *)(*(longlong *)(lVar2 + 0x18) + 0x10) & (longlong)(int)~(uint)param_3;
    cVar3 = FUN_100070980(lVar2,uVar7);
    uVar4 = uVar7;
    if ((cVar3 == '\0') &&
       ((uVar4 = FUN_100073b30(lVar2,uVar7),
        param_2 <= (*(ulonglong *)(*(longlong *)(lVar2 + 0x18) + 0x10) & uVar4) - uVar7 ||
        (uVar7 = uVar4, uVar4 == 0xffffffffffffffff)))) {
      return uVar7;
    }
    lVar5 = FUN_100066e00(lVar2,uVar4);
    lVar6 = FUN_100066d70(lVar2,uVar4);
    param_1 = *(ulonglong *)(*(longlong *)(lVar2 + 0x18) + 0x10) & lVar5 + lVar6;
  }
  return 0xffffffffffffffff;
}

