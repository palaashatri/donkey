// requested: get_encoding_bpu_by_name
// resolved: get_encoding_bpu_by_name @ 1001d52b0


undefined8 get_encoding_bpu_by_name(longlong param_1)

{
  int iVar1;
  
                    /* 0x1d52b0  585  get_encoding_bpu_by_name */
  if ((param_1 != 0) && (iVar1 = _strnicmp(param_1,&UNK_1019a4eb0,4), iVar1 == 0)) {
    if (*(char *)(param_1 + 4) == '1') {
      if (*(char *)(param_1 + 5) == '6') {
        return 2;
      }
    }
    else if ((*(char *)(param_1 + 4) == '3') && (*(char *)(param_1 + 5) == '2')) {
      return 4;
    }
  }
  return 1;
}

