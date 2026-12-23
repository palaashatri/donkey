// requested: dirtree_get_nodename
// resolved: dirtree_get_id @ 10033bd90


undefined * dirtree_get_id(longlong param_1)

{
                    /* 0x33bd90  350  dirtree_get_id
                       0x33bd90  351  dirtree_get_nodename */
  if (*(longlong *)(*(longlong *)(param_1 + 0x28) + 0x18) == 0) {
    return &UNK_10198c24b;
  }
  return *(undefined **)(*(longlong *)(param_1 + 0x28) + 0x10);
}

