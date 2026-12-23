// requested: 0x13005b870
// resolved: FUN_13005b870 @ 13005b870


undefined8 * FUN_13005b870(undefined8 *param_1,ulonglong param_2)

{
  *param_1 = &UNK_130150368;
  FUN_1300487f0();
  if (param_1[0xc0] != 0) {
    param_1[0xc1] = 0;
    func_0x00013006127a();
    param_1[0xc0] = 0;
    param_1[0xc2] = 0;
  }
  FUN_130016f90(param_1 + 0xbe);
  if (param_1[0x16] != 0) {
    param_1[0x17] = 0;
    func_0x00013006127a();
    param_1[0x16] = 0;
    param_1[0x18] = 0;
  }
  if (param_1[0x13] != 0) {
    param_1[0x14] = 0;
    func_0x00013006127a();
    param_1[0x13] = 0;
    param_1[0x15] = 0;
  }
  param_1[0xf] = &UNK_1301501f8;
  func_0x000130061a4e();
  *param_1 = &UNK_1301501f8;
  func_0x000130061a4e(param_1);
  if ((param_2 & 1) != 0) {
    if ((param_2 & 4) == 0) {
      func_0x00013006127a(param_1);
      return param_1;
    }
    _guard_check_icall(param_1,0x6f8);
  }
  return param_1;
}

