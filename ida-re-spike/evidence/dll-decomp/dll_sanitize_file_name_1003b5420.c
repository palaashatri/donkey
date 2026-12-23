// requested: sanitize_file_name
// resolved: sanitize_file_name @ 1003b5420


ulonglong sanitize_file_name(byte *param_1,longlong param_2)

{
  byte *pbVar1;
  undefined1 *puVar2;
  byte bVar3;
  undefined1 *puVar4;
  undefined1 *puVar5;
  undefined8 uVar6;
  char *pcVar7;
  
                    /* 0x3b5420  1583  sanitize_file_name */
  puVar4 = (undefined1 *)func_0x0001015f0dd8(param_1,0x2f);
  puVar5 = (undefined1 *)func_0x0001015f0dd8(param_1,0x5c);
  puVar2 = puVar5;
  if (puVar5 < puVar4) {
    puVar2 = puVar4;
  }
  do {
    if (puVar2 == (undefined1 *)0x0) {
code_r0x0001003b54cc:
      if (*param_1 == 0) {
        if (param_2 == 0) {
          return (ulonglong)puVar5 & 0xffffffffffffff00;
        }
        qtmpnam(param_1,param_2);
      }
      bVar3 = *param_1;
      while (bVar3 != 0) {
        if ((bVar3 < 0x40) && ((0x80000400ffffffffU >> ((ulonglong)bVar3 & 0x3f) & 1) != 0)) {
          *param_1 = 0x5f;
        }
        pbVar1 = param_1 + 1;
        param_1 = param_1 + 1;
        bVar3 = *pbVar1;
      }
      return 1;
    }
    bVar3 = puVar2[1];
    if (0x1f < bVar3) {
code_r0x0001003b54b6:
      uVar6 = func_0x0001015f0e20(puVar2);
      puVar5 = (undefined1 *)func_0x0001015f0dc6(param_1,puVar2 + 1,uVar6);
      goto code_r0x0001003b54cc;
    }
    pcVar7 = puVar2 + 1;
    do {
      if (bVar3 == 0) break;
      bVar3 = pcVar7[1];
      pcVar7 = pcVar7 + 1;
    } while (bVar3 < 0x20);
    if (*pcVar7 != '\0') goto code_r0x0001003b54b6;
    *puVar2 = 0;
    puVar4 = (undefined1 *)func_0x0001015f0dd8(param_1,0x2f);
    puVar5 = (undefined1 *)func_0x0001015f0dd8(param_1,0x5c);
    puVar2 = puVar5;
    if (puVar5 < puVar4) {
      puVar2 = puVar4;
    }
  } while( true );
}

