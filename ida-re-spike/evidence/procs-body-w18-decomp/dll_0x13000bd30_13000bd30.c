// requested: 0x13000bd30
// resolved: FUN_13000bd30 @ 13000bd30


void FUN_13000bd30(longlong param_1,longlong *param_2,undefined8 param_3,undefined8 param_4)

{
  undefined8 uVar1;
  longlong lVar2;
  size_t sVar3;
  longlong local_28 [4];
  
  if (*(longlong *)(*(longlong *)(param_1 + 0x18) + 0x28) == 0) {
    FUN_13000bcd0(param_2,"end of file",param_3,param_4);
    return;
  }
  (**(code **)(*param_2 + 0x98))();
  (**(code **)(*param_2 + 0x30))(param_2,*(undefined8 *)(*(longlong *)(param_1 + 0x18) + 0x28),0x1b)
  ;
  local_28[0] = 0;
  local_28[1] = 0;
  local_28[2] = 0;
  uVar1 = getinf(0x10);
  lVar2 = get_ea_name(local_28,uVar1,3,0);
  if (0 < lVar2) {
    sVar3 = strlen(*(char **)(*(longlong *)(param_1 + 0x18) + 0x28));
    do {
      (**(code **)(*param_2 + 0x58))(param_2,0x20);
      sVar3 = sVar3 + 1;
    } while (sVar3 < 8);
    (**(code **)(*param_2 + 0x30))(param_2,local_28[0],0);
  }
  (**(code **)(*param_2 + 0x78))(param_2,0xffff);
  if (local_28[0] != 0) {
    local_28[1] = 0;
    qfree();
  }
  return;
}

