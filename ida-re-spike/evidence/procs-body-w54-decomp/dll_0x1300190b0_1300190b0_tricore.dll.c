// requested: 0x1300190b0
// resolved: FUN_1300190b0 @ 1300190b0


void FUN_1300190b0(longlong param_1,longlong *param_2,undefined8 param_3,undefined8 param_4)

{
  undefined8 uVar1;
  longlong lVar2;
  longlong local_28 [4];
  
  if (*(longlong *)(*(longlong *)(param_1 + 0x18) + 0x28) == 0) {
    FUN_1300186f0(param_2,"end of file",param_3,param_4);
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
    (**(code **)(*param_2 + 0x58))(param_2,0x20);
    (**(code **)(*param_2 + 0x30))(param_2,*(undefined8 *)(*(longlong *)(param_1 + 0x18) + 0x30),0);
    (**(code **)(*param_2 + 0x58))(param_2,0x20);
    (**(code **)(*param_2 + 0x30))(param_2,local_28[0],0);
  }
  (**(code **)(*param_2 + 0x78))(param_2,0xffff);
  if (local_28[0] != 0) {
    local_28[1] = 0;
    qfree();
  }
  return;
}

