// requested: print_idcv
// resolved: print_idcv @ 100347660


undefined1 print_idcv(undefined8 param_1,undefined8 param_2,undefined8 param_3,undefined4 param_4)

{
  char cVar1;
  longlong *plVar2;
  longlong *plVar3;
  undefined1 uVar4;
  longlong lStack_18;
  undefined8 uStack_10;
  
                    /* 0x347660  1313  print_idcv */
  lStack_18 = 0;
  uStack_10 = 0;
  lStack_18 = FUN_1015ef998(0x28);
  *(longlong *)lStack_18 = lStack_18;
  *(longlong *)(lStack_18 + 8) = lStack_18;
  *(longlong *)(lStack_18 + 0x10) = lStack_18;
  *(undefined2 *)(lStack_18 + 0x18) = 0x101;
  uVar4 = FUN_100344600(param_1,param_2,param_3,param_4,&lStack_18);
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

