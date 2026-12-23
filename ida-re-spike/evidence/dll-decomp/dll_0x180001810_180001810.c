// requested: 0x180001810
// resolved: FUN_180001810 @ 180001810


undefined8 * FUN_180001810(undefined8 *param_1,ulonglong param_2)

{
  *param_1 = &PTR_FUN_18000ccd8;
  param_1[0xd] = &PTR_FUN_18000cce8;
  qfree(param_1[0x18]);
  qfree(param_1[0xf]);
  param_1[0x1e] = 0;
  clr_module_data(DAT_180011180);
  if (param_1[0x1b] != 0) {
    param_1[0x1c] = 0;
    qfree();
    param_1[0x1b] = 0;
    param_1[0x1d] = 0;
  }
  if (param_1[0x14] != 0) {
    param_1[0x15] = 0;
    qfree();
    param_1[0x14] = 0;
    param_1[0x16] = 0;
  }
  param_1[0xd] = &PTR_LAB_18000c598;
  remove_event_listener(param_1 + 0xd);
  *param_1 = &PTR_LAB_18000c5a8;
  if ((param_2 & 1) != 0) {
    if ((param_2 & 4) == 0) {
      qfree(param_1);
    }
    else {
      _guard_check_icall();
    }
  }
  return param_1;
}

