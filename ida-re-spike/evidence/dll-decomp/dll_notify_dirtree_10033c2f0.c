// requested: notify_dirtree
// resolved: notify_dirtree @ 10033c2f0


void notify_dirtree(longlong param_1,char param_2,undefined8 param_3)

{
                    /* 0x33c2f0  1239  notify_dirtree */
  if (param_2 == '\0') {
    *(int *)(param_1 + 0x68) = *(int *)(param_1 + 0x68) + 1;
    FUN_10006c370(0x46,*(undefined8 *)(param_1 + 0x20));
    FUN_100336330(param_1,0x46,param_3);
  }
  return;
}

