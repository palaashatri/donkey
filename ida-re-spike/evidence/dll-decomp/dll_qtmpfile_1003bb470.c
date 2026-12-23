// requested: qtmpfile
// resolved: qtmpfile @ 1003bb470


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void qtmpfile(void)

{
  char cVar1;
  int iVar2;
  longlong lVar3;
  undefined *puVar4;
  undefined1 auStack_168 [32];
  longlong lStack_148;
  undefined *puStack_140;
  longlong lStack_138;
  undefined8 uStack_130;
  undefined1 auStack_128 [272];
  ulonglong uStack_18;
  
                    /* 0x3bb470  1455  qtmpfile */
  uStack_18 = _DAT_101fb7140 ^ (ulonglong)auStack_168;
  lVar3 = qtmpnam(auStack_128,0x104);
  if (lVar3 == 0) {
    func_0x0001003b4090(1);
    goto code_r0x0001003bb53e;
  }
  puStack_140 = (undefined *)0x0;
  lStack_138 = 0;
  uStack_130 = 0;
  cVar1 = utf8_utf16(&puStack_140,auStack_128,0xffffffff);
  if (cVar1 == '\0') {
code_r0x0001003bb512:
    lStack_148 = 0;
code_r0x0001003bb517:
    func_0x0001003b4090(1);
  }
  else {
    puVar4 = &UNK_1019c0b80;
    if (lStack_138 != 0) {
      puVar4 = puStack_140;
    }
    iVar2 = _wfopen_s(&lStack_148,puVar4,&UNK_1019c83a0);
    if (iVar2 != 0) goto code_r0x0001003bb512;
    if (lStack_148 == 0) goto code_r0x0001003bb517;
  }
  if (puStack_140 != (undefined *)0x0) {
    lStack_138 = 0;
    qfree();
  }
code_r0x0001003bb53e:
  FUN_1015efaf0(uStack_18 ^ (ulonglong)auStack_168);
  return;
}

