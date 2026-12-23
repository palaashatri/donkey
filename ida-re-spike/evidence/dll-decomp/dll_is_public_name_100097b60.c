// requested: is_public_name
// resolved: is_public_name @ 100097b60


uint is_public_name(void)

{
  uint uVar1;
  
                    /* 0x97b60  1021  is_public_name */
  uVar1 = get_aflags();
  return CONCAT31((uint3)(uVar1 >> 10),(char)(uVar1 >> 2)) & 0xffffff01;
}

