// requested: get_arg_addrs
// resolved: get_arg_addrs @ 100270ea0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void get_arg_addrs(longlong *param_1,ulonglong param_2)

{
  char cVar1;
  int iVar2;
  undefined8 uVar3;
  longlong lVar4;
  ulonglong uVar5;
  undefined1 auStack_468 [32];
  undefined4 uStack_448;
  undefined1 *puStack_438;
  undefined1 *puStack_430;
  undefined1 auStack_428 [1024];
  ulonglong uStack_28;
  
                    /* 0x270ea0  530  get_arg_addrs */
  uStack_28 = _DAT_101fb7140 ^ (ulonglong)auStack_468;
  uVar3 = ea2node(param_2);
  uStack_448 = 0x53;
  lVar4 = netnode_supval(uVar3,0x1e,auStack_428,0x400);
  if (0 < lVar4) {
    puStack_438 = auStack_428;
    param_1[1] = 0;
    puStack_430 = auStack_428 + lVar4;
    if (auStack_428 < puStack_430) {
      do {
        cVar1 = func_0x0001003b6bc0();
        if (cVar1 == '\0') {
          lVar4 = unpack_dq(&puStack_438,puStack_430);
          uVar5 = param_2 - lVar4;
        }
        else {
          iVar2 = unpack_dd();
          uVar5 = (ulonglong)(uint)((int)param_2 - iVar2);
          if (uVar5 == 0xffffffff) {
            uVar5 = 0xffffffffffffffff;
          }
        }
        if (uVar5 == param_2) {
          uVar5 = 0xffffffffffffffff;
        }
        if ((ulonglong)param_1[2] < param_1[1] + 1U) {
          lVar4 = qvector_reserve(param_1,*param_1,param_1[1] + 1U,8);
          *param_1 = lVar4;
        }
        *(ulonglong *)(*param_1 + param_1[1] * 8) = uVar5;
        param_1[1] = param_1[1] + 1;
      } while (puStack_438 < puStack_430);
    }
  }
  FUN_1015efaf0(uStack_28 ^ (ulonglong)auStack_468);
  return;
}

