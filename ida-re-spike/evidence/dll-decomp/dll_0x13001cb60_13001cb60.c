// requested: 0x13001cb60
// resolved: FUN_13001cb60 @ 13001cb60


undefined8 * FUN_13001cb60(undefined8 *param_1,ulonglong param_2)

{
  if (param_1[0x28] != 0) {
    param_1[0x29] = 0;
    func_0x00013002baab();
    param_1[0x28] = 0;
    param_1[0x2a] = 0;
  }
  if (param_1[0x24] != 0) {
    param_1[0x25] = 0;
    func_0x00013002baab();
    param_1[0x24] = 0;
    param_1[0x26] = 0;
  }
  if (param_1[0x21] != 0) {
    param_1[0x22] = 0;
    func_0x00013002baab();
    param_1[0x21] = 0;
    param_1[0x23] = 0;
  }
  if (param_1[0x14] != 0) {
    FUN_13001ff30(param_1 + 0x14,0);
    func_0x00013002baab(param_1[0x14]);
    param_1[0x14] = 0;
    param_1[0x16] = 0;
  }
  param_1[0x10] = &UNK_130045180;
  func_0x00013002be3b();
  *param_1 = &UNK_130045180;
  func_0x00013002be3b(param_1);
  if ((param_2 & 1) != 0) {
    if ((param_2 & 4) == 0) {
      func_0x00013002baab(param_1);
    }
    else {
      _guard_check_icall(param_1,0x278);
    }
  }
  return param_1;
}

