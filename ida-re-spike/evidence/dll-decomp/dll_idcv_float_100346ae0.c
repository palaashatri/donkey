// requested: idcv_float
// resolved: idcv_float @ 100346ae0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void idcv_float(char *param_1)

{
  char cVar1;
  longlong lVar2;
  undefined1 auStack_48 [32];
  undefined *puStack_28;
  undefined4 uStack_20;
  undefined4 uStack_1c;
  undefined4 uStack_18;
  undefined4 uStack_14;
  ulonglong uStack_10;
  
                    /* 0x346ae0  925  idcv_float */
  uStack_10 = _DAT_101fb7140 ^ (ulonglong)auStack_48;
  if (param_1 == (char *)0x0) {
code_r0x000100346afd:
    func_0x0001003b4090(0x5fb);
    FUN_1015efaf0(uStack_10 ^ (ulonglong)auStack_48);
    return;
  }
  do {
    cVar1 = *param_1;
    if (cVar1 == '\x02') {
      eltoe(*(undefined8 *)(param_1 + 8),param_1 + 8);
      goto code_r0x000100346bc3;
    }
    if (cVar1 == '\x03') goto code_r0x000100346bc6;
    if (cVar1 == '\a') {
      puStack_28 = &UNK_10198c24b;
      if (*(longlong *)(param_1 + 0x10) != 0) {
        puStack_28 = *(undefined **)(param_1 + 8);
      }
      asctoreal(&puStack_28,&uStack_20);
      free_idcv(param_1);
      *(undefined4 *)(param_1 + 8) = uStack_20;
      *(undefined4 *)(param_1 + 0xc) = uStack_1c;
      *(undefined4 *)(param_1 + 0x10) = uStack_18;
      *(undefined4 *)(param_1 + 0x14) = uStack_14;
code_r0x000100346bc3:
      *param_1 = '\x03';
code_r0x000100346bc6:
      FUN_1015efaf0(uStack_10 ^ (ulonglong)auStack_48);
      return;
    }
    if (cVar1 == '\t') {
      eltoe(*(undefined8 *)(param_1 + 8),param_1 + 8);
      goto code_r0x000100346bc3;
    }
    if (cVar1 != '\n') goto code_r0x000100346afd;
    lVar2 = deref_idcv(param_1,2);
    if (lVar2 == 0) {
      get_qerrno();
      FUN_1015efaf0(uStack_10 ^ (ulonglong)auStack_48);
      return;
    }
  } while( true );
}

