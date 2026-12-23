// requested: 0x130016db0
// resolved: FUN_130016db0 @ 130016db0


void FUN_130016db0(longlong *param_1,longlong param_2,longlong param_3)

{
  longlong local_28;
  undefined8 local_20;
  undefined8 local_18;
  
  local_28 = 0;
  local_20 = 0;
  local_18 = 0;
  FUN_130016e30(param_1,&local_28,param_3);
  netnode_setblob(*(undefined8 *)(param_2 + 0x98),local_28,local_20,param_3,0x173);
  if (local_28 != 0) {
    local_20 = 0;
    qfree();
  }
  return;
}

