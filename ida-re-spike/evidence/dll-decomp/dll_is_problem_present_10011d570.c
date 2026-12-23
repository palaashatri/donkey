// requested: is_problem_present
// resolved: is_problem_present @ 10011d570


bool is_problem_present(byte param_1,undefined8 param_2)

{
  longlong lVar1;
  
                    /* 0x11d570  1020  is_problem_present */
  lVar1 = func_0x000100363820(*(undefined8 **)(lRam0000000101fddb40 + 0x668) +
                              (ulonglong)param_1 + 0x108,
                              **(undefined8 **)(lRam0000000101fddb40 + 0x668),param_2,0x141);
  return lVar1 != 0;
}

