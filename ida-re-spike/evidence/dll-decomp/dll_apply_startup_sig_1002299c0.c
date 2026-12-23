// requested: apply_startup_sig
// resolved: apply_startup_sig @ 1002299c0


undefined1 apply_startup_sig(undefined8 param_1,undefined8 param_2)

{
  char cVar1;
  longlong *plVar2;
  longlong *plVar3;
  undefined1 uVar4;
  longlong lStack_18;
  undefined8 uStack_10;
  
                    /* 0x2299c0  60  apply_startup_sig */
  lStack_18 = 0;
  uStack_10 = 0;
  lStack_18 = FUN_1015ef998(0x28);
  *(longlong *)lStack_18 = lStack_18;
  *(longlong *)(lStack_18 + 8) = lStack_18;
  *(longlong *)(lStack_18 + 0x10) = lStack_18;
  *(undefined2 *)(lStack_18 + 0x18) = 0x101;
  uVar4 = FUN_100226190(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_1,param_2,&lStack_18);
  cVar1 = *(char *)((longlong)*(longlong **)(lStack_18 + 8) + 0x19);
  plVar3 = *(longlong **)(lStack_18 + 8);
  while (cVar1 == '\0') {
    FUN_100061000(&lStack_18,&lStack_18,plVar3[2]);
    plVar2 = (longlong *)*plVar3;
    func_0x0001015ef9d4(plVar3,0x28);
    plVar3 = plVar2;
    cVar1 = *(char *)((longlong)plVar2 + 0x19);
  }
  func_0x0001015ef9d4(lStack_18,0x28);
  return uVar4;
}

