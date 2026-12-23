// requested: set_dbgmem_source
// resolved: set_dbgmem_source @ 1000c0c20


void set_dbgmem_source(longlong param_1,longlong param_2,longlong param_3)

{
  char cVar1;
  longlong lVar2;
  longlong *plVar3;
  longlong *plVar4;
  longlong *plVar5;
  
                    /* 0xc0c20  1615  set_dbgmem_source */
  plVar4 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  if (param_1 == 0) {
    plVar4[0x51] = 0;
    plVar4[0x52] = 0;
    plVar4[0x53] = 0;
    if ((*(byte *)(*plVar4 + 0x48) & 1) == 0) {
      *(int *)(plVar4 + 0x54) = (int)plVar4[0x54] + 1;
      *(undefined1 *)((longlong)plVar4 + 0x2a4) = 1;
      FUN_1002b06b0(plVar4);
      *(undefined1 *)((longlong)plVar4 + 0x2a4) = 0;
      if (0 < (int)plVar4[0x54]) {
        *(int *)(plVar4 + 0x54) = (int)plVar4[0x54] + -1;
      }
    }
    lVar2 = plVar4[0x5d];
    cVar1 = *(char *)((longlong)*(longlong **)(lVar2 + 8) + 0x19);
    plVar5 = *(longlong **)(lVar2 + 8);
    while (cVar1 == '\0') {
      FUN_100060fa0(plVar4 + 0x5d,plVar4 + 0x5d,plVar5[2]);
      plVar3 = (longlong *)*plVar5;
      func_0x0001015ef9d4(plVar5,0x38);
      plVar5 = plVar3;
      cVar1 = *(char *)((longlong)plVar3 + 0x19);
    }
    *(longlong *)(lVar2 + 8) = lVar2;
    *(longlong *)lVar2 = lVar2;
    *(longlong *)(lVar2 + 0x10) = lVar2;
    plVar4[0x5e] = 0;
    plVar4[100] = -1;
    FUN_10008b450(plVar4,0,0xffffffffffffffff);
    FUN_1000c0260(plVar4);
  }
  else {
    plVar4[0x51] = param_1;
    plVar4[0x52] = param_2;
    plVar4[0x53] = param_3;
    func_0x0001002e79b0();
  }
  if (plVar4[0x56] != 0) {
    plVar4[0x57] = 0;
    qfree();
    plVar4[0x56] = 0;
    plVar4[0x58] = 0;
  }
  plVar4[0x59] = 0;
  *(undefined1 *)((longlong)plVar4 + 0x2a5) = 0;
  func_0x00010002c4a0(*plVar4,0xffffffffffffffff,0);
  lVar2 = plVar4[0x5b];
  FUN_100060eb0(plVar4 + 0x5b,plVar4 + 0x5b,*(undefined8 *)(lVar2 + 8));
  *(longlong *)(lVar2 + 8) = lVar2;
  *(longlong *)lVar2 = lVar2;
  *(longlong *)(lVar2 + 0x10) = lVar2;
  plVar4[0x5c] = 0;
  plVar4[100] = -1;
  func_0x00010002c4a0(*plVar4,0xffffffffffffffff,0xfffffffffffffffe);
  lVar2 = *(longlong *)(lRam0000000101fddb40 + 0x718);
  FUN_10010d570(lVar2 + 8);
  *(undefined8 *)(lVar2 + 0x20) = *(undefined8 *)(lVar2 + 8);
  *(undefined8 *)(lVar2 + 0x68) = 0;
  *(undefined1 *)(lVar2 + 0x78) = 0;
  return;
}

