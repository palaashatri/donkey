// requested: get_segm_by_sel
// resolved: get_segm_by_sel @ 100084450


undefined8 get_segm_by_sel(undefined8 param_1)

{
  longlong lVar1;
  undefined8 uVar2;
  undefined8 auStackX_10 [3];
  
                    /* 0x84450  769  get_segm_by_sel */
  lVar1 = FUN_1000806c0(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_1,&UNK_1000832f0,
                        auStackX_10);
  uVar2 = 0;
  if (lVar1 != -1) {
    uVar2 = auStackX_10[0];
  }
  return uVar2;
}

