// requested: is_diff_merge_mode
// resolved: is_diff_merge_mode @ 100131ba0


ulonglong is_diff_merge_mode(void)

{
  ulonglong in_RAX;
  
                    /* 0x131ba0  994  is_diff_merge_mode */
  if ((bRam0000000101fddcc0 & 3) != 0) {
    in_RAX = 0;
    if (((cRam0000000101fddde0 == '\x04') || (cRam0000000101fddde0 == '\x05')) ||
       (cRam0000000101fddde1 == '\x04')) {
      return 1;
    }
  }
  return in_RAX & 0xffffffffffffff00;
}

