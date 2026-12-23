// requested: del_frame
// resolved: del_frame @ 100256a30


ulonglong del_frame(longlong param_1)

{
  undefined8 uVar1;
  byte bVar2;
  int iVar3;
  ulonglong uVar4;
  ulonglong in_RAX;
  undefined8 uStackX_10;
  longlong lStackX_18;
  ulonglong in_stack_ffffffffffffffe8;
  
                    /* 0x256a30  283  del_frame */
  uVar1 = *(undefined8 *)(lRam0000000101fddb40 + 0x668);
  if (param_1 == 0) {
    return in_RAX & 0xffffffffffffff00;
  }
  uStackX_10 = 0;
  get_func_frame(&uStackX_10);
  iVar3 = get_tinfo_property(uStackX_10,0x10);
  if (0 < iVar3) {
    in_stack_ffffffffffffffe8 = 0;
    set_tinfo_property4(&uStackX_10,10,0,(longlong)iVar3,0,0);
  }
  FUN_1000ce160(uVar1,&uStackX_10);
  *(ulonglong *)(param_1 + 0x10) = *(ulonglong *)(param_1 + 0x10) & 0xffffffffffffffef;
  *(undefined8 *)(param_1 + 0x18) = 0xffffffffffffffff;
  *(undefined8 *)(param_1 + 0x20) = 0;
  *(undefined2 *)(param_1 + 0x28) = 0;
  uVar4 = func_0x000100131b40();
  if ((uVar4 & 2) == 0) {
    FUN_10021c510(uVar1,param_1,FUN_1002516e0,0,in_stack_ffffffffffffffe8 & 0xffffffffffffff00);
  }
  lStackX_18 = param_1;
  func_0x0001002242a0(param_1,1);
  FUN_10006c370(0x25,param_1);
  func_0x0001002242a0(param_1,0);
  bVar2 = FUN_1002220a0(uVar1,param_1,0);
  clear_tinfo_t(&uStackX_10);
  return (ulonglong)bVar2;
}

