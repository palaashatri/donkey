// requested: create_nodeval_diff_source
// resolved: create_nodeval_diff_source @ 100131110


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void create_nodeval_diff_source
               (undefined8 param_1,undefined4 param_2,undefined4 param_3,undefined8 param_4,
               undefined1 param_5,undefined4 param_6,longlong *param_7)

{
  longlong *plVar1;
  undefined1 auStack_78 [32];
  undefined8 uStack_58;
  undefined1 uStack_50;
  undefined4 uStack_48;
  longlong *plStack_40;
  longlong lStack_38;
  longlong *plStack_30;
  ulonglong uStack_28;
  
                    /* 0x131110  231  create_nodeval_diff_source */
  uStack_28 = _DAT_101fb7140 ^ (ulonglong)auStack_78;
  plStack_30 = param_7;
  lStack_38 = FUN_1015ef998(0x60);
  if (lStack_38 != 0) {
    plStack_40 = param_7;
    uStack_48 = param_6;
    uStack_50 = param_5;
    uStack_58 = param_4;
    FUN_1001289c0(lStack_38,param_1,param_2,param_3);
  }
  plVar1 = (longlong *)param_7[7];
  if (plVar1 != (longlong *)0x0) {
    (**(code **)(*plVar1 + 0x20))(plVar1,plVar1 != param_7);
    param_7[7] = 0;
  }
  FUN_1015efaf0(uStack_28 ^ (ulonglong)auStack_78);
  return;
}

