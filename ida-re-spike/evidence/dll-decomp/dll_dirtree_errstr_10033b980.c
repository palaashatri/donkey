// requested: dirtree_errstr
// resolved: dirtree_errstr @ 10033b980


undefined * dirtree_errstr(byte param_1)

{
                    /* 0x33b980  341  dirtree_errstr */
  if (param_1 < 10) {
    return *(undefined **)(&UNK_1019bf780 + (ulonglong)param_1 * 8);
  }
  return &UNK_10198c268;
}

