// requested: addr_from_tag
// resolved: addr_from_tag @ 10009fcb0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void addr_from_tag(undefined8 param_1,longlong param_2)

{
  undefined1 auStack_48 [32];
  undefined4 uStack_28;
  undefined4 uStack_24;
  undefined4 uStack_20;
  undefined4 uStack_1c;
  undefined1 uStack_18;
  ulonglong uStack_10;
  
                    /* 0x9fcb0  36  addr_from_tag */
  uStack_10 = _DAT_101fb7140 ^ (ulonglong)auStack_48;
  uStack_28 = *(undefined4 *)(param_2 + 2);
  uStack_24 = *(undefined4 *)(param_2 + 6);
  uStack_20 = *(undefined4 *)(param_2 + 10);
  uStack_1c = *(undefined4 *)(param_2 + 0xe);
  uStack_18 = 0;
  qsscanf(&uStack_28,&UNK_1019907a8,param_1);
  FUN_1015efaf0(uStack_10 ^ (ulonglong)auStack_48);
  return;
}

