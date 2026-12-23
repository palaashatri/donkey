// requested: get_special_folder
// resolved: get_special_folder @ 1003b6730


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void get_special_folder(undefined8 param_1,ulonglong param_2,undefined4 param_3)

{
  int iVar1;
  longlong lVar2;
  undefined *puVar3;
  undefined1 auStack_288 [32];
  undefined1 *puStack_268;
  undefined *puStack_258;
  longlong lStack_250;
  undefined8 uStack_248;
  undefined1 auStack_238 [528];
  ulonglong uStack_28;
  
                    /* 0x3b6730  788  get_special_folder */
  uStack_28 = _DAT_101fb7140 ^ (ulonglong)auStack_288;
  if (0x103 < param_2) {
    if (pcRam0000000101fe6540 == (code *)0x0) {
      lVar2 = LoadLibraryA(&UNK_1019c7fa8);
      if (lVar2 != 0) {
        pcRam0000000101fe6540 = (code *)GetProcAddress(lVar2,&UNK_1019c7fb8);
      }
      if (pcRam0000000101fe6540 == (code *)0x0) goto code_r0x0001003b681f;
    }
    puStack_268 = auStack_238;
    iVar1 = (*pcRam0000000101fe6540)(0,param_3,0,0);
    if (iVar1 == 0) {
      puStack_258 = (undefined *)0x0;
      lStack_250 = 0;
      uStack_248 = 0;
      utf16_utf8(&puStack_258,auStack_238,0xffffffff);
      puVar3 = &UNK_10198c24b;
      if (lStack_250 != 0) {
        puVar3 = puStack_258;
      }
      qstrncpy(param_1,puVar3,param_2);
      if (puStack_258 != (undefined *)0x0) {
        lStack_250 = 0;
        func_0x0001003afc60();
      }
    }
  }
code_r0x0001003b681f:
  FUN_1015efaf0(uStack_28 ^ (ulonglong)auStack_288);
  return;
}

