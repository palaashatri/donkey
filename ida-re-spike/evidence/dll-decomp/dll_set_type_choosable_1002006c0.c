// requested: set_type_choosable
// resolved: set_type_choosable @ 1002006c0


void set_type_choosable(undefined8 param_1,undefined4 param_2,byte param_3)

{
  longlong *plVar1;
  longlong lVar2;
  undefined8 uVar3;
  undefined8 unaff_RDI;
  
                    /* 0x2006c0  1699  set_type_choosable */
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  uVar3 = FUN_1001f88c0(plVar1,param_1,param_2);
  FUN_1001fa3d0(plVar1,uVar3,0,param_3 ^ 1,unaff_RDI);
  lVar2 = func_0x0001001826a0(*(undefined8 *)(*plVar1 + 0x730),uVar3);
  if (lVar2 != 0) {
    if (param_3 == 0) {
      *(uint *)(lVar2 + 0x1c) = *(uint *)(lVar2 + 0x1c) | 8;
      return;
    }
    *(uint *)(lVar2 + 0x1c) = *(uint *)(lVar2 + 0x1c) & 0xfffffff7;
  }
  return;
}

