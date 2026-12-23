// requested: get_problem_name
// resolved: get_problem_name @ 10011d540


undefined * get_problem_name(byte param_1,char param_2)

{
                    /* 0x11d540  755  get_problem_name */
  if (0xf < (byte)(param_1 - 1)) {
    return &UNK_101999390;
  }
  if (param_2 == '\0') {
    return *(undefined **)(&UNK_101998dc0 + (ulonglong)param_1 * 0x18);
  }
  return *(undefined **)(&UNK_101998dc8 + (ulonglong)param_1 * 0x18);
}

