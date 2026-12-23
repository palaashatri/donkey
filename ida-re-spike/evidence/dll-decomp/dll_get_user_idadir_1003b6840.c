// requested: get_user_idadir
// resolved: get_user_idadir @ 1003b6840


undefined * get_user_idadir(void)

{
  longlong *plVar1;
  
                    /* 0x3b6840  833  get_user_idadir */
  plVar1 = (longlong *)FUN_1003b61b0();
  if (((undefined8 *)*plVar1)[1] == 0) {
    return &UNK_10198c24b;
  }
  return *(undefined **)*plVar1;
}

