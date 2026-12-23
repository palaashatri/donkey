// requested: 0x180050680
// resolved: FUN_180050680 @ 180050680


void FUN_180050680(undefined4 *param_1,undefined8 *param_2)

{
  undefined4 uVar1;
  
  uVar1 = (**(code **)*param_2)(param_2,4);
  *param_1 = uVar1;
  uVar1 = (**(code **)*param_2)(param_2,1);
  param_1[1] = uVar1;
  uVar1 = (**(code **)*param_2)(param_2,2);
  param_1[2] = uVar1;
  uVar1 = (**(code **)*param_2)(param_2,0x1f);
  param_1[3] = uVar1;
  uVar1 = (**(code **)*param_2)(param_2,0);
  param_1[4] = uVar1;
  return;
}

