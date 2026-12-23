// requested: call_idc_func
// resolved: call_idc_func @ 100345920


undefined1
call_idc_func(undefined8 param_1,undefined8 param_2,undefined8 param_3,undefined4 param_4,
             undefined8 param_5,undefined8 param_6)

{
  undefined1 uVar1;
  undefined1 auStack_a8 [160];
  
                    /* 0x345920  148  call_idc_func */
  FUN_10033d320(auStack_a8,param_6,0);
  uVar1 = FUN_100345400(auStack_a8,param_2,0,param_4,param_3,param_1,param_5);
  FUN_10033d5c0(auStack_a8);
  return uVar1;
}

