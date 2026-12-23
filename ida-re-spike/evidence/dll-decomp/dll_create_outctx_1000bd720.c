// requested: create_outctx
// resolved: create_outctx @ 1000bd720


undefined8 create_outctx(undefined8 param_1,undefined8 param_2,undefined4 param_3)

{
  longlong lVar1;
  undefined8 uVar2;
  
                    /* 0xbd720  238  create_outctx */
  lVar1 = FUN_1015ef998(200);
  if (lVar1 == 0) {
    return 0;
  }
  uVar2 = FUN_1000b5810(lVar1,param_1,param_2,param_3);
  return uVar2;
}

