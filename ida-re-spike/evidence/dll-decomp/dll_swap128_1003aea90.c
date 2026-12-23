// requested: swap128
// resolved: swap128 @ 1003aea90


void swap128(undefined8 *param_1)

{
  undefined8 uVar1;
  undefined8 uVar2;
  
                    /* 0x3aea90  1754  swap128 */
  uVar1 = func_0x0001003b3bd0(*param_1);
  uVar2 = func_0x0001003b3bd0(param_1[1]);
  *param_1 = uVar2;
  param_1[1] = uVar1;
  return;
}

