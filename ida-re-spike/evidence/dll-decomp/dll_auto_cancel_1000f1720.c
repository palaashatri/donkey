// requested: auto_cancel
// resolved: auto_cancel @ 1000f1720


void auto_cancel(ulonglong param_1,ulonglong param_2)

{
  longlong lVar1;
  longlong *plVar2;
  ulonglong uVar3;
  undefined8 uVar4;
  undefined8 uVar5;
  ulonglong uVar6;
  
                    /* 0xf1720  71  auto_cancel */
  plVar2 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  uVar3 = FUN_1001da070(*plVar2,10);
  if ((uVar3 & 0x20) != 0) {
    uVar3 = param_1;
    if (param_1 <= param_2) {
      uVar3 = param_2;
      param_2 = param_1;
    }
    lVar1 = *(longlong *)(*plVar2 + 0x5e0);
    uVar6 = 0xfffffffffffffffe;
    if (uVar3 != 0xffffffffffffffff) {
      uVar6 = uVar3;
    }
    if (param_2 != uVar6) {
      FUN_1000f1130(lVar1,1,param_2,uVar6);
      FUN_1000f1130(lVar1,2,param_2,uVar6);
      FUN_1000f1130(lVar1,3,param_2,uVar6);
      FUN_1000f1130(lVar1,6,param_2,uVar6);
      FUN_1000ebca0(lVar1 + 0x470,param_2,uVar6);
      FUN_1000ebca0(lVar1 + 0x4b8,param_2,uVar6);
      uVar4 = FUN_10006ac40(plVar2,param_2);
      uVar5 = FUN_10006af90(plVar2,uVar6);
      func_0x000100363950(lVar1 + 0x38,*plVar2,uVar4,uVar5,0x41);
      func_0x000100363950(lVar1 + 0x38,*plVar2,uVar4,uVar5,0x50);
      func_0x000100363950(lVar1 + 0x50,*plVar2,uVar4,uVar5,0x41);
    }
  }
  return;
}

