// requested: 0x180006310
// resolved: FUN_180006310 @ 180006310


void FUN_180006310(longlong *param_1,undefined8 param_2,longlong param_3)

{
  ulonglong uVar1;
  longlong lVar2;
  
  uVar1 = param_3 + 1;
  if ((ulonglong)param_1[2] < uVar1) {
    lVar2 = func_0x0001800698ce(param_1,*param_1,uVar1,1);
    *param_1 = lVar2;
  }
  param_1[1] = uVar1;
  func_0x00018006b092(*param_1,param_2,param_3);
  *(undefined1 *)(param_3 + *param_1) = 0;
  return;
}

