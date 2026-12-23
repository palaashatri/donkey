// requested: dirtree_is_orderable
// resolved: dirtree_is_orderable @ 10033bf00


uint dirtree_is_orderable(longlong param_1)

{
  uint uVar1;
  
                    /* 0x33bf00  356  dirtree_is_orderable */
  uVar1 = *(uint *)(*(longlong *)(param_1 + 0x28) + 8);
  return CONCAT31((uint3)(uVar1 >> 10),(char)(uVar1 >> 2)) & 0xffffff01;
}

