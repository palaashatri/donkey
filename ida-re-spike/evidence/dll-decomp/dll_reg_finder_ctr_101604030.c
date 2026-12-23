// requested: reg_finder_ctr
// resolved: reg_finder_ctr @ 101604030


void reg_finder_ctr(longlong param_1)

{
  undefined8 *puVar1;
  longlong *plVar2;
  longlong lVar3;
  
                    /* 0x1604030  1518  reg_finder_ctr */
  puVar1 = (undefined8 *)qalloc_or_throw(0x20);
  if (puVar1 == (undefined8 *)0x0) {
    puVar1 = (undefined8 *)0x0;
  }
  else {
    *puVar1 = 0;
    puVar1[1] = 0;
    puVar1[2] = 0;
    puVar1[3] = 0;
    *puVar1 = 0;
    puVar1[1] = 0;
    puVar1[2] = 0;
    puVar1[3] = 0;
  }
  *(undefined8 **)(param_1 + 0xc0) = puVar1;
  plVar2 = (longlong *)FUN_1015ef998(0x10);
  if (plVar2 == (longlong *)0x0) {
    plVar2 = (longlong *)0x0;
  }
  else {
    *plVar2 = 0;
    plVar2[1] = 0;
    *plVar2 = 0;
    plVar2[1] = 0;
    lVar3 = FUN_1015ef998(0x40);
    *(longlong *)lVar3 = lVar3;
    *(longlong *)(lVar3 + 8) = lVar3;
    *(longlong *)(lVar3 + 0x10) = lVar3;
    *(undefined2 *)(lVar3 + 0x18) = 0x101;
    *plVar2 = lVar3;
  }
  *(longlong **)(param_1 + 200) = plVar2;
  plVar2 = (longlong *)FUN_1015ef998(0x10);
  if (plVar2 == (longlong *)0x0) {
    *(undefined8 *)(param_1 + 0xe8) = 0;
    return;
  }
  *plVar2 = 0;
  plVar2[1] = 0;
  *plVar2 = 0;
  plVar2[1] = 0;
  lVar3 = FUN_1015ef998(0x30);
  *(longlong *)lVar3 = lVar3;
  *(longlong *)(lVar3 + 8) = lVar3;
  *(longlong *)(lVar3 + 0x10) = lVar3;
  *(undefined2 *)(lVar3 + 0x18) = 0x101;
  *plVar2 = lVar3;
  *(longlong **)(param_1 + 0xe8) = plVar2;
  return;
}

