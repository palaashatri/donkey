// requested: copy_named_type
// resolved: copy_named_type @ 100284d20


undefined4 copy_named_type(undefined8 param_1,undefined8 param_2,undefined8 param_3)

{
  char cVar1;
  longlong *plVar2;
  longlong *plVar3;
  undefined4 uVar4;
  longlong lStack_18;
  undefined8 uStack_10;
  
                    /* 0x284d20  206  copy_named_type */
  lStack_18 = 0;
  uStack_10 = 0;
  lStack_18 = FUN_1015ef998(0x40);
  *(longlong *)lStack_18 = lStack_18;
  *(longlong *)(lStack_18 + 8) = lStack_18;
  *(longlong *)(lStack_18 + 0x10) = lStack_18;
  *(undefined2 *)(lStack_18 + 0x18) = 0x101;
  uVar4 = FUN_1002742f0(param_1,param_2,param_3,&lStack_18,0);
  cVar1 = *(char *)((longlong)*(longlong **)(lStack_18 + 8) + 0x19);
  plVar3 = *(longlong **)(lStack_18 + 8);
  while (cVar1 == '\0') {
    FUN_10007edf0(&lStack_18,&lStack_18,plVar3[2]);
    plVar2 = (longlong *)*plVar3;
    if (plVar3[4] != 0) {
      plVar3[5] = 0;
      func_0x0001003afc60();
      plVar3[4] = 0;
      plVar3[6] = 0;
    }
    func_0x0001015ef9d4(plVar3,0x40);
    plVar3 = plVar2;
    cVar1 = *(char *)((longlong)plVar2 + 0x19);
  }
  func_0x0001015ef9d4(lStack_18,0x40);
  return uVar4;
}

