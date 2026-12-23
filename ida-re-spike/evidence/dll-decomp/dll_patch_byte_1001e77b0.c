// requested: patch_byte
// resolved: patch_byte @ 1001e77b0


undefined4 patch_byte(undefined8 param_1,ulonglong param_2)

{
  longlong *plVar1;
  ulonglong uVar2;
  char cVar3;
  uint uVar4;
  undefined8 uVar5;
  ulonglong uVar6;
  longlong lVar7;
  ulonglong uStackX_18;
  
                    /* 0x1e77b0  1285  patch_byte */
  plVar1 = *(longlong **)(lRam0000000101fddb40 + 0x668);
  uVar4 = FUN_1000739b0();
  lVar7 = 0;
  if (uVar4 < 0x40) {
    lVar7 = 1L << ((byte)uVar4 & 0x3f);
  }
  param_2 = param_2 & lVar7 - 1U;
  cVar3 = FUN_100070960(plVar1,param_1);
  uVar6 = 0xffffffffffffffff;
  if ((cVar3 == '\0') ||
     (FUN_10006f6a0(plVar1,&uStackX_18,param_1), uVar6 = uStackX_18, uStackX_18 != param_2)) {
    uVar4 = FUN_10007a960(*(undefined8 *)(*plVar1 + 0x668),param_1,param_2,3);
    if (uVar4 != 0) {
      if ((uVar4 & 1) != 0) {
        uVar5 = FUN_10006ac40(plVar1,param_1);
        cVar3 = func_0x000100363820(plVar1 + 0xf1,*plVar1,uVar5,0x1050);
        if (cVar3 == '\0') {
          FUN_10016ada0(plVar1 + 0xf1,*plVar1,uVar5,uVar6);
        }
        else {
          uVar2 = func_0x000100363820();
          if (uVar2 == param_2) {
            FUN_10016c650(plVar1 + 0xf1,*plVar1,uVar5);
          }
        }
      }
      FUN_10006c370(0x35,param_1,uVar6);
      return 1;
    }
  }
  return 0;
}

