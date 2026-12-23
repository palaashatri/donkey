// requested: linearray_t_dtr
// resolved: linearray_t_dtr @ 100138c40


void linearray_t_dtr(longlong param_1)

{
                    /* 0x138c40  1066  linearray_t_dtr */
  FUN_100036860(param_1,0);
  *(undefined4 *)(param_1 + 0x2c) = 0xffffffff;
                    /* WARNING: Could not recover jumptable at 0x0001003afc60. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  free(*(undefined8 *)(param_1 + 0x18));
  return;
}

