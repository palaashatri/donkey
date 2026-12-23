// requested: get_encoding_bpu
// resolved: get_encoding_bpu @ 1001d5220


undefined8 get_encoding_bpu(int param_1)

{
  longlong lVar1;
  int iVar2;
  ulonglong uVar3;
  undefined *puVar4;
  
                    /* 0x1d5220  584  get_encoding_bpu */
  if (0 < param_1) {
    uVar3 = (ulonglong)param_1;
    if (uVar3 < *(ulonglong *)(*(longlong *)(lRam0000000101fddb40 + 0x618) + 0x10)) {
      lVar1 = *(longlong *)(*(longlong *)(lRam0000000101fddb40 + 0x618) + 8);
      puVar4 = &UNK_10198c24b;
      if (*(longlong *)(lVar1 + 8 + uVar3 * 0x18) != 0) {
        puVar4 = *(undefined **)(lVar1 + uVar3 * 0x18);
      }
      if ((puVar4 != (undefined *)0x0) && (iVar2 = _strnicmp(puVar4,&UNK_1019a4eb0,4), iVar2 == 0))
      {
        if (puVar4[4] == '1') {
          if (puVar4[5] == '6') {
            return 2;
          }
        }
        else if ((puVar4[4] == '3') && (puVar4[5] == '2')) {
          return 4;
        }
      }
    }
  }
  return 1;
}

