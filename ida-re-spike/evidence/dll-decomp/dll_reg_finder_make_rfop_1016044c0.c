// requested: reg_finder_make_rfop
// resolved: reg_finder_make_rfop @ 1016044c0


void reg_finder_make_rfop
               (undefined8 param_1,undefined4 *param_2,undefined8 param_3,undefined8 param_4,
               undefined8 param_5)

{
  undefined4 *puVar1;
  undefined1 auStackX_10 [24];
  
                    /* 0x16044c0  1526  reg_finder_make_rfop */
  puVar1 = (undefined4 *)FUN_101601330(param_1,auStackX_10,param_3,param_4,param_5);
  *param_2 = *puVar1;
  return;
}

