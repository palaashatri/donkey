// requested: 0x130016d00
// resolved: FUN_130016d00 @ 130016d00


undefined1 FUN_130016d00(longlong *param_1,longlong param_2,longlong param_3)

{
  undefined1 uVar1;
  longlong lVar2;
  undefined8 uVar3;
  ulonglong local_38;
  longlong local_30;
  ulonglong local_28;
  longlong local_20;
  undefined8 local_18;
  
  local_28 = 0;
  local_20 = 0;
  local_18 = 0;
  lVar2 = netnode_qgetblob(*(undefined8 *)(param_2 + 0x98),&local_28,1,param_3,0x173);
  if (lVar2 < 1) {
    uVar1 = 0;
  }
  else {
    local_38 = local_28;
    local_30 = local_28 + local_20;
    uVar3 = FUN_130016760(param_1,&local_38,param_3);
    uVar1 = (undefined1)uVar3;
  }
  if (local_28 != 0) {
    local_20 = 0;
    qfree();
  }
  return uVar1;
}

