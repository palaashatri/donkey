// requested: 0x130016e30
// resolved: FUN_130016e30 @ 130016e30


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

void FUN_130016e30(longlong *param_1,longlong *param_2,longlong param_3)

{
  ulonglong uVar1;
  longlong lVar2;
  ulonglong uVar3;
  size_t sVar4;
  longlong *plVar5;
  longlong *plVar6;
  undefined1 auStack_98 [32];
  undefined1 local_78 [3];
  undefined1 local_75 [5];
  undefined1 local_70 [10];
  undefined1 local_66 [6];
  undefined1 local_60 [10];
  undefined1 local_56 [6];
  undefined1 local_50 [10];
  undefined1 local_46 [6];
  ulonglong local_40;
  
  local_40 = DAT_130028100 ^ (ulonglong)auStack_98;
  if ((ulonglong)param_2[2] < param_2[1] + 1U) {
    lVar2 = qvector_reserve(param_2,*param_2,param_2[1] + 1U,1);
    *param_2 = lVar2;
  }
  *(undefined1 *)(*param_2 + param_2[1]) = 1;
  param_2[1] = param_2[1] + 1;
  FUN_130016950(param_2,(int)param_1[3]);
  FUN_1300169f0(param_2,(short)param_1[1]);
  plVar5 = (longlong *)*param_1;
  plVar6 = plVar5 + param_1[1] * 4;
  for (; plVar5 != plVar6; plVar5 = plVar5 + 4) {
    lVar2 = pack_dq(local_70,local_66,*plVar5 - param_3);
    sVar4 = lVar2 - (longlong)local_70;
    if (sVar4 != 0) {
      uVar1 = param_2[1];
      uVar3 = uVar1 + sVar4;
      if (uVar3 < uVar1) {
        uVar3 = 0x7fffffffffffffff;
      }
      FUN_1300094d0(param_2,uVar3);
      memcpy((void *)(*param_2 + uVar1),local_70,sVar4);
    }
    lVar2 = pack_dq(local_60,local_56,-plVar5[1]);
    sVar4 = lVar2 - (longlong)local_60;
    if (sVar4 != 0) {
      uVar1 = param_2[1];
      uVar3 = uVar1 + sVar4;
      if (uVar3 < uVar1) {
        uVar3 = 0x7fffffffffffffff;
      }
      FUN_1300094d0(param_2,uVar3);
      memcpy((void *)(*param_2 + uVar1),local_60,sVar4);
    }
    lVar2 = pack_dq(local_50,local_46,plVar5[2]);
    sVar4 = lVar2 - (longlong)local_50;
    if (sVar4 != 0) {
      uVar1 = param_2[1];
      uVar3 = uVar1 + sVar4;
      if (uVar3 < uVar1) {
        uVar3 = 0x7fffffffffffffff;
      }
      FUN_1300094d0(param_2,uVar3);
      memcpy((void *)(*param_2 + uVar1),local_50,sVar4);
    }
    lVar2 = pack_dw(local_78,local_75,(short)plVar5[3]);
    sVar4 = lVar2 - (longlong)local_78;
    if (sVar4 != 0) {
      uVar1 = param_2[1];
      uVar3 = uVar1 + sVar4;
      if (uVar3 < uVar1) {
        uVar3 = 0x7fffffffffffffff;
      }
      FUN_1300094d0(param_2,uVar3);
      memcpy((void *)(*param_2 + uVar1),local_78,sVar4);
    }
  }
  return;
}

