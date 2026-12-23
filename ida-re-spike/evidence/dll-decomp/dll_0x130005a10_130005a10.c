// requested: 0x130005a10
// resolved: FUN_130005a10 @ 130005a10


undefined8 * FUN_130005a10(undefined8 *param_1,ulonglong param_2)

{
  FUN_130005880(param_1 + 0x10);
  *param_1 = &UNK_13000db80;
  func_0x000130007374(param_1);
  if ((param_2 & 1) != 0) {
    if ((param_2 & 4) == 0) {
      func_0x00013000729c(param_1);
      return param_1;
    }
    _guard_check_icall(param_1,0xf0);
  }
  return param_1;
}

