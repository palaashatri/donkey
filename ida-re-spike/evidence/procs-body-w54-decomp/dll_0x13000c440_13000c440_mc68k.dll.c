// requested: 0x13000c440
// resolved: FUN_13000c440 @ 13000c440


void FUN_13000c440(longlong param_1)

{
  ulonglong local_res8 [4];
  
  local_res8[0] = (ulonglong)*(ushort *)(param_1 + 0xb8);
  netnode_supset(*(undefined8 *)(param_1 + 0x78),0xffffffffffffffff,local_res8,8,0x41);
  return;
}

