// requested: linearray_t_beginning
// resolved: linearray_t_beginning @ 100138be0


ulonglong linearray_t_beginning(longlong param_1)

{
  longlong *plVar1;
  ulonglong in_RAX;
  ulonglong uVar2;
  
                    /* 0x138be0  1062  linearray_t_beginning */
  plVar1 = *(longlong **)(param_1 + 0x18);
  if ((int)plVar1[1] < 1) {
                    /* WARNING: Could not recover jumptable at 0x000100138bf4. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar2 = (**(code **)(*plVar1 + 0x48))(plVar1,*(undefined8 *)(param_1 + 0x20));
    return uVar2;
  }
  return in_RAX & 0xffffffffffffff00;
}

