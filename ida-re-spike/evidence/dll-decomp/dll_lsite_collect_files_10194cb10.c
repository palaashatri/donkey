// requested: lsite_collect_files
// resolved: lsite_collect_files @ 10194cb10


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void lsite_collect_files(undefined8 param_1,undefined8 param_2,undefined8 param_3,undefined8 param_4
                        ,undefined1 param_5,longlong *param_6,undefined8 param_7)

{
  undefined8 *puVar1;
  longlong *plVar2;
  undefined1 auStack_c8 [32];
  undefined1 uStack_a8;
  undefined1 *puStack_a0;
  undefined8 uStack_98;
  undefined1 *puStack_88;
  undefined1 auStack_80 [56];
  undefined8 uStack_48;
  longlong *plStack_40;
  ulonglong uStack_38;
  
                    /* 0x194cb10  1104  lsite_collect_files */
  uStack_38 = _DAT_101fb7140 ^ (ulonglong)auStack_c8;
  plStack_40 = param_6;
  puStack_88 = auStack_80;
  uStack_48 = 0;
  puVar1 = (undefined8 *)param_6[7];
  if (puVar1 != (undefined8 *)0x0) {
    uStack_48 = (**(code **)*puVar1)(puVar1,auStack_80);
  }
  uStack_98 = param_7;
  puStack_a0 = auStack_80;
  uStack_a8 = param_5;
  FUN_101945980(param_1,param_2,param_3,param_4);
  plVar2 = (longlong *)param_6[7];
  if (plVar2 != (longlong *)0x0) {
    (**(code **)(*plVar2 + 0x20))(plVar2,plVar2 != param_6);
    param_6[7] = 0;
  }
  FUN_1015efaf0(uStack_38 ^ (ulonglong)auStack_c8);
  return;
}

