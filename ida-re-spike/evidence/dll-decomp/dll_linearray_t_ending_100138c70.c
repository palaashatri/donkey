// requested: linearray_t_ending
// resolved: linearray_t_ending @ 100138c70


longlong linearray_t_ending(longlong param_1)

{
  longlong *plVar1;
  longlong lVar2;
  
                    /* 0x138c70  1067  linearray_t_ending */
  plVar1 = *(longlong **)(param_1 + 0x18);
  if ((int)plVar1[1] < *(int *)(param_1 + 8)) {
    return (ulonglong)(uint3)((uint)*(int *)(param_1 + 8) >> 8) << 8;
  }
                    /* WARNING: Could not recover jumptable at 0x000100138c87. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  lVar2 = (**(code **)(*plVar1 + 0x50))(plVar1,*(undefined8 *)(param_1 + 0x20));
  return lVar2;
}

