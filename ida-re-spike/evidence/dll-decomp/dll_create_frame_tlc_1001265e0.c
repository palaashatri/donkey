// requested: create_frame_tlc
// resolved: create_frame_tlc @ 1001265e0


undefined8 create_frame_tlc(undefined8 param_1,undefined8 param_2,undefined8 param_3)

{
  longlong lVar1;
  undefined8 uVar2;
  
                    /* 0x1265e0  220  create_frame_tlc */
  lVar1 = FUN_1015ef998(0xa8);
  if (lVar1 == 0) {
    return 0;
  }
  uVar2 = FUN_10011ffa0(lVar1,param_1,param_2,param_3,1);
  return uVar2;
}

