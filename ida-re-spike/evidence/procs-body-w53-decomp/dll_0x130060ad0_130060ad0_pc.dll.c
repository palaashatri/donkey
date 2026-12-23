// requested: 0x130060ad0
// resolved: FUN_130060ad0 @ 130060ad0


void FUN_130060ad0(ulonglong *param_1,undefined8 *param_2)

{
  undefined8 uVar1;
  undefined8 *puVar2;
  
  puVar2 = (undefined8 *)*param_1;
  if ((param_2 < puVar2) || (puVar2 + param_1[2] <= param_2)) {
    if (param_1[2] < param_1[1] + 1) {
      puVar2 = (undefined8 *)func_0x0001300612b0();
      *param_1 = (ulonglong)puVar2;
    }
    puVar2[param_1[1]] = *param_2;
    param_1[1] = param_1[1] + 1;
    return;
  }
  uVar1 = *param_2;
  if (param_1[2] < param_1[1] + 1) {
    puVar2 = (undefined8 *)func_0x0001300612b0();
    *param_1 = (ulonglong)puVar2;
  }
  puVar2[param_1[1]] = uVar1;
  param_1[1] = param_1[1] + 1;
  return;
}

