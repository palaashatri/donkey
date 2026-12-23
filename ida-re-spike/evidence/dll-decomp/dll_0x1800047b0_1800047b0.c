// requested: 0x1800047b0
// resolved: FUN_1800047b0 @ 1800047b0


undefined8 * FUN_1800047b0(undefined8 *param_1,uint param_2)

{
  *param_1 = &UNK_180070138;
  param_1[0xd] = &UNK_180070148;
  (**(code **)callui_exref)(0x44a,param_1 + 0x13);
  if (param_1[0x154] != 0) {
    param_1[0x155] = 0;
    func_0x00018006987a();
    param_1[0x154] = 0;
    param_1[0x156] = 0;
  }
  param_1[0x151] = &UNK_18006fde8;
  func_0x0001800699c4();
  FUN_180069e10(param_1 + 0x25,0x18,100,FUN_180003cb0);
  if (param_1[0x22] != 0) {
    param_1[0x23] = 0;
    func_0x00018006987a();
    param_1[0x22] = 0;
    param_1[0x24] = 0;
  }
  FUN_1800413f0(param_1 + 0x13);
  if (param_1[0xf] != 0) {
    param_1[0x10] = 0;
    func_0x00018006987a();
    param_1[0xf] = 0;
    param_1[0x11] = 0;
  }
  param_1[0xd] = &UNK_18006fde8;
  func_0x0001800699c4(param_1 + 0xd);
  *param_1 = &UNK_18006fdf8;
  if ((param_2 & 1) != 0) {
    if ((param_2 & 4) == 0) {
      func_0x00018006987a(param_1);
    }
    else {
      _guard_check_icall(param_1,0xad8);
    }
  }
  return param_1;
}

