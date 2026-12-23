// requested: set_tail_owner
// resolved: set_tail_owner @ 100224490


undefined8 set_tail_owner(longlong param_1,undefined8 param_2)

{
  longlong lVar1;
  char cVar2;
  longlong lVar3;
  undefined8 uVar4;
  
                    /* 0x224490  1691  set_tail_owner */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  lVar3 = FUN_10021a210(lVar1,param_1,param_2);
  uVar4 = 0;
  if (lVar3 != 0) {
    uVar4 = *(undefined8 *)(param_1 + 0x18);
    *(undefined8 *)(param_1 + 0x18) = param_2;
    cVar2 = FUN_10013bc90(lVar1 + 0x588,param_1);
    if (cVar2 != '\0') {
      FUN_10013af10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588,param_1);
      FUN_10006c370(0x21,param_1);
      FUN_10013bc10(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x588,param_1);
    }
    FUN_10006c370(0x2a,param_1,param_2,uVar4);
    uVar4 = 1;
  }
  return uVar4;
}

