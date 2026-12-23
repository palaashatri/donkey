// requested: tiplace_t__generate
// resolved: tiplace_t__generate @ 1001273b0


undefined4
tiplace_t__generate(longlong param_1,longlong param_2,undefined4 *param_3,undefined1 *param_4,
                   undefined8 param_5,longlong param_6,undefined4 param_7)

{
  undefined4 uVar1;
  undefined1 auStack_168 [108];
  undefined4 uStack_fc;
  longlong lStack_90;
  undefined8 uStack_88;
  undefined8 uStack_80;
  longlong lStack_48;
  undefined8 uStack_40;
  undefined8 uStack_38;
  longlong lStack_30;
  undefined8 uStack_28;
  undefined8 uStack_20;
  
                    /* 0x1273b0  1789  tiplace_t__generate */
  *param_4 = 6;
  *param_3 = 0;
  FUN_10011fdf0(auStack_168,uRam0000000101fddb40,param_6,*(undefined4 *)(param_1 + 0x10),
                *(undefined8 *)(param_1 + 0x18));
  FUN_100126180(auStack_168,param_2,param_7);
  if (*(char *)(param_6 + 0x38) == '\0') {
    FUN_100122510(auStack_168);
  }
  else {
    FUN_100122940(auStack_168,-(uint)(*(char *)(param_6 + 0x3b) != '\0') & 0x40000);
  }
  *param_3 = uStack_fc;
  uVar1 = *(undefined4 *)(param_2 + 8);
  if (lStack_30 != 0) {
    uStack_28 = 0;
    qfree();
    lStack_30 = 0;
    uStack_20 = 0;
  }
  if (lStack_48 != 0) {
    uStack_40 = 0;
    qfree();
    lStack_48 = 0;
    uStack_38 = 0;
  }
  if (lStack_90 != 0) {
    uStack_88 = 0;
    qfree();
    lStack_90 = 0;
    uStack_80 = 0;
  }
  FUN_1000b5a40(auStack_168);
  return uVar1;
}

