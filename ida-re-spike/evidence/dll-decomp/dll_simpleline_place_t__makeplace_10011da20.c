// requested: simpleline_place_t__makeplace
// resolved: simpleline_place_t__makeplace @ 10011da20


void simpleline_place_t__makeplace
               (undefined8 param_1,undefined8 param_2,undefined4 param_3,undefined4 param_4)

{
  undefined8 *puVar1;
  
                    /* 0x11da20  1730  simpleline_place_t__makeplace */
  puVar1 = (undefined8 *)qalloc_or_throw(0x18);
  if (puVar1 == (undefined8 *)0x0) {
    uRam0000000000000008 = param_4;
    uRam0000000000000010 = param_3;
    return;
  }
  *(undefined4 *)(puVar1 + 2) = 0;
  *puVar1 = &UNK_101999400;
  *(undefined4 *)(puVar1 + 1) = 0;
  *(undefined4 *)(puVar1 + 2) = param_3;
  *(undefined4 *)(puVar1 + 1) = param_4;
  return;
}

