// requested: reg_finder_dtr
// resolved: reg_finder_dtr @ 101604140


void reg_finder_dtr(longlong param_1)

{
  longlong *plVar1;
  longlong lVar2;
  
                    /* 0x1604140  1519  reg_finder_dtr */
  plVar1 = *(longlong **)(param_1 + 0xc0);
  if (plVar1 != (longlong *)0x0) {
    if (*plVar1 != 0) {
      FUN_101602820(plVar1,0);
      qfree(*plVar1);
      *plVar1 = 0;
      plVar1[2] = 0;
    }
    qfree(plVar1);
  }
  *(undefined8 *)(param_1 + 0xc0) = 0;
  lVar2 = *(longlong *)(param_1 + 200);
  if (lVar2 != 0) {
    FUN_1015fb230(lVar2);
    func_0x0001015ef9d4(lVar2,0x10);
  }
  *(undefined8 *)(param_1 + 200) = 0;
  lVar2 = *(longlong *)(param_1 + 0xe8);
  if (lVar2 != 0) {
    FUN_10002a7c0(lVar2);
    func_0x0001015ef9d4(lVar2,0x10);
  }
  *(undefined8 *)(param_1 + 0xe8) = 0;
  return;
}

