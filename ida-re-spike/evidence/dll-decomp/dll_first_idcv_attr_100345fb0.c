// requested: first_idcv_attr
// resolved: first_idcv_attr @ 100345fb0


undefined * first_idcv_attr(char *param_1)

{
  longlong *plVar1;
  
                    /* 0x345fb0  473  first_idcv_attr */
  if (((param_1 == (char *)0x0) || (*param_1 != '\x05')) ||
     (plVar1 = *(longlong **)**(longlong **)(param_1 + 8),
     plVar1 == (longlong *)**(longlong **)(param_1 + 8))) {
    return (undefined *)0x0;
  }
  if (plVar1[5] == 0) {
    return &UNK_10198c24b;
  }
  return (undefined *)plVar1[4];
}

