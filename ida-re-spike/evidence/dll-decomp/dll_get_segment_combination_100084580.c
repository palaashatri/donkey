// requested: get_segment_combination
// resolved: get_segment_combination @ 100084580


undefined * get_segment_combination(byte param_1)

{
                    /* 0x84580  777  get_segment_combination */
  if (param_1 < 8) {
    return *(undefined **)(&UNK_101993530 + (ulonglong)param_1 * 8);
  }
  return &UNK_10198f3cf;
}

