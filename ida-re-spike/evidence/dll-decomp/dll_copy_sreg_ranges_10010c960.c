// requested: copy_sreg_ranges
// resolved: copy_sreg_ranges @ 10010c960


void copy_sreg_ranges(int param_1,int param_2,undefined1 param_3)

{
  int iVar1;
  int iVar2;
  longlong lVar3;
  undefined8 uVar4;
  undefined8 uVar5;
  
                    /* 0x10c960  207  copy_sreg_ranges */
  lVar3 = (*(longlong **)(lRam0000000101fddb40 + 0x668))[2];
  iVar1 = *(int *)(lVar3 + 0x44);
  if ((((iVar1 <= param_1) && (iVar2 = *(int *)(lVar3 + 0x48), param_1 <= iVar2)) &&
      (iVar1 <= param_2)) && (param_2 <= iVar2)) {
    uVar5 = *(undefined8 *)(**(longlong **)(lRam0000000101fddb40 + 0x668) + 0x6c8);
    uVar4 = FUN_100107ac0(uVar5,param_1);
    uVar5 = FUN_100107ac0(uVar5,param_2);
    FUN_1001060a0(uVar4,uVar5,param_3);
  }
  return;
}

