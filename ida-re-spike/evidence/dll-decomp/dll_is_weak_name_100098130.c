// requested: is_weak_name
// resolved: is_weak_name @ 100098130


uint is_weak_name(void)

{
  uint uVar1;
  
                    /* 0x98130  1039  is_weak_name */
  uVar1 = get_aflags();
  return CONCAT31((uint3)(uVar1 >> 0xb),(char)(uVar1 >> 3)) & 0xffffff01;
}

