// requested: op_offset
// resolved: op_offset @ 1000c4000


void op_offset(undefined8 param_1,undefined4 param_2,undefined4 param_3,undefined8 param_4,
              undefined8 param_5,undefined8 param_6)

{
  undefined8 uStack_28;
  undefined8 uStack_20;
  undefined8 uStack_18;
  undefined4 uStack_10;
  
                    /* 0xc4000  1249  op_offset */
  uStack_20 = param_5;
  uStack_18 = param_6;
  uStack_28 = param_4;
  uStack_10 = param_3;
  FUN_1000c3210(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_1,param_2,&uStack_28);
  return;
}

