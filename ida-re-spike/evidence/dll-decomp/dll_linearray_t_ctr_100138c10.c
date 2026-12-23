// requested: linearray_t_ctr
// resolved: linearray_t_ctr @ 100138c10


void linearray_t_ctr(longlong param_1,undefined8 param_2)

{
                    /* 0x138c10  1064  linearray_t_ctr */
  *(undefined8 *)(param_1 + 0x20) = param_2;
  *(undefined8 *)(param_1 + 0x18) = 0;
  *(undefined1 *)(param_1 + 0x28) = 0;
  *(undefined4 *)(param_1 + 0x2c) = 0;
  *(undefined4 *)(param_1 + 0x4c) = 0;
  *(undefined4 *)(param_1 + 0x48) = 0xffffffff;
  return;
}

