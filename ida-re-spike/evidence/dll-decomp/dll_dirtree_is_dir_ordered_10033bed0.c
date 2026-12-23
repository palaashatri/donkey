// requested: dirtree_is_dir_ordered
// resolved: dirtree_is_dir_ordered @ 10033bed0


ulonglong dirtree_is_dir_ordered(longlong param_1,ulonglong param_2)

{
  ulonglong in_RAX;
  
                    /* 0x33bed0  355  dirtree_is_dir_ordered */
  if ((param_2 < *(ulonglong *)(param_1 + 0x38)) &&
     (in_RAX = *(ulonglong *)(param_1 + 0x30), (*(byte *)(param_2 * 0xc0 + 0xb8 + in_RAX) & 4) != 0)
     ) {
    return CONCAT71((int7)(in_RAX >> 8),1);
  }
  return in_RAX & 0xffffffffffffff00;
}

