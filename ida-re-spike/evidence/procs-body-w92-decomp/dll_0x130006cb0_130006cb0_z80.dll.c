// requested: 0x130006cb0
// resolved: FUN_130006cb0 @ 130006cb0


void FUN_130006cb0(longlong param_1,int param_2)

{
  *(int *)(param_1 + 0xe0) = (int)(char)(&DAT_13000da20)[param_2];
  *(undefined ***)(*(longlong *)(param_1 + 0x10) + 0x28) = &PTR_DAT_13000d970;
  if ((*(byte *)(param_1 + 0xe0) & 0x3b) != 0) {
    *(undefined ***)(*(longlong *)(param_1 + 0x10) + 0x28) = &PTR_DAT_13000d9a0;
  }
  if ((*(byte *)(param_1 + 0xe0) & 0x19) != 0) {
    *(undefined ***)(*(longlong *)(param_1 + 0x10) + 0x28) = &PTR_DAT_13000d9e8;
  }
  if ((*(byte *)(param_1 + 0xe0) & 0x20) != 0) {
    *(undefined ***)(*(longlong *)(param_1 + 0x10) + 0x28) = &PTR_DAT_13000da10;
  }
  return;
}

