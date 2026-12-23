// requested: lex_get_file_line
// resolved: lex_get_file_line @ 10035c540


undefined8 lex_get_file_line(longlong param_1,undefined4 *param_2,undefined8 *param_3,int param_4)

{
  undefined *puVar1;
  undefined8 uVar2;
  undefined4 uVar3;
  
                    /* 0x35c540  1053  lex_get_file_line */
  puVar1 = &UNK_10198c24b;
  uVar3 = *(undefined4 *)(param_1 + 0x138);
  if (*(longlong *)(param_1 + 0x148) != 0) {
    puVar1 = *(undefined **)(param_1 + 0x140);
  }
  uVar2 = *(undefined8 *)(param_1 + 0x130);
  if (0 < param_4) {
    param_4 = *(int *)(param_1 + 0x118) - param_4;
    if (param_4 < 0) {
      return 0;
    }
    uVar3 = *(undefined4 *)(*(longlong *)(param_1 + 0x110) + 0x20 + (longlong)param_4 * 0x28);
    uVar2 = *(undefined8 *)(*(longlong *)(param_1 + 0x110) + (longlong)param_4 * 0x28);
    puVar1 = &UNK_1019c12e8;
  }
  if (param_2 != (undefined4 *)0x0) {
    *param_2 = uVar3;
  }
  if (param_3 != (undefined8 *)0x0) {
    *param_3 = puVar1;
  }
  return uVar2;
}

