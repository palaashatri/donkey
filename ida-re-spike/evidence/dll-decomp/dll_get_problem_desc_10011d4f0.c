// requested: get_problem_desc
// resolved: get_problem_desc @ 10011d4f0


undefined8 get_problem_desc(undefined8 param_1,byte param_2,undefined8 param_3)

{
  undefined8 uVar1;
  
                    /* 0x11d4f0  754  get_problem_desc */
  if (param_2 < 0x11) {
    uVar1 = func_0x0001003638f0(*(undefined8 **)(lRam0000000101fddb40 + 0x668) +
                                (ulonglong)param_2 + 0x108,
                                **(undefined8 **)(lRam0000000101fddb40 + 0x668),param_1,param_3,
                                0x153);
    return uVar1;
  }
  return 0xffffffffffffffff;
}

