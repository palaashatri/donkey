// requested: correct_address
// resolved: correct_address @ 10020ed00


ulonglong correct_address(ulonglong param_1,ulonglong param_2,longlong param_3,longlong param_4,
                         char param_5)

{
                    /* 0x20ed00  209  correct_address */
  if ((param_1 == 0xffffffffffffffff) ||
     ((param_5 == '\0' && ((param_1 < param_2 || (param_2 + param_4 <= param_1)))))) {
    return param_1;
  }
  return param_3 + (param_1 - param_2);
}

