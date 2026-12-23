// requested: get_mapping
// resolved: get_mapping @ 100185930


undefined8 get_mapping(longlong *param_1,longlong *param_2,longlong *param_3,undefined4 param_4)

{
  longlong *plVar1;
  
                    /* 0x185930  687  get_mapping */
  plVar1 = (longlong *)FUN_10013aea0(*(longlong *)(lRam0000000101fddb40 + 0x668) + 0x7e0,param_4);
  if (plVar1 == (longlong *)0x0) {
    return 0;
  }
  if (param_1 != (longlong *)0x0) {
    *param_1 = *plVar1;
  }
  if (param_2 != (longlong *)0x0) {
    *param_2 = plVar1[2];
  }
  if (param_3 != (longlong *)0x0) {
    *param_3 = plVar1[1] - *plVar1;
  }
  return 1;
}

