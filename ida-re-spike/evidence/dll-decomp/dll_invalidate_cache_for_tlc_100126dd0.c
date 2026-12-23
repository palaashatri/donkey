// requested: invalidate_cache_for_tlc
// resolved: invalidate_cache_for_tlc @ 100126dd0


void invalidate_cache_for_tlc(longlong *param_1)

{
  longlong *plVar1;
  longlong lVar2;
  longlong *plVar3;
  longlong lVar4;
  longlong *plVar5;
  
                    /* 0x126dd0  967  invalidate_cache_for_tlc */
  lVar2 = *(longlong *)(lRam0000000101fddb40 + 0x658);
  lVar4 = (**(code **)(*param_1 + 8))();
  plVar5 = *(longlong **)(lVar2 + 0x10);
  plVar1 = plVar5 + *(longlong *)(lVar2 + 0x18);
  while( true ) {
    if (plVar5 == plVar1) {
      return;
    }
    plVar3 = (longlong *)*plVar5;
    if (plVar3[2] == lVar4) break;
    plVar5 = plVar5 + 1;
  }
  if (plVar3 != (longlong *)0x0) {
    plVar3[2] = 0;
    if (plVar3[3] != 0) {
      FUN_100036860(plVar3 + 3,0);
      func_0x0001003afc60(plVar3[3]);
      plVar3[3] = 0;
      plVar3[5] = 0;
    }
    FUN_10011fcd0(plVar3,plVar3,*(undefined8 *)(*plVar3 + 8));
    func_0x0001015ef9d4(*plVar3,0x90);
    func_0x0001015ef9d4(plVar3,0x38);
  }
  func_0x0001015f0dc6(plVar5,plVar5 + 1,
                      ((*(longlong *)(lVar2 + 0x18) * 8 - (longlong)plVar5) +
                       *(longlong *)(lVar2 + 0x10) >> 3) * 8 + -8);
  *(longlong *)(lVar2 + 0x18) = *(longlong *)(lVar2 + 0x18) + -1;
  return;
}

