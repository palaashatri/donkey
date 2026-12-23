// requested: lex_init_file
// resolved: lex_init_file @ 10035c680


/* WARNING: Removing unreachable block (ram,0x000100358a58) */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

ulonglong lex_init_file(longlong param_1,longlong param_2)

{
  undefined8 *puVar1;
  longlong lVar2;
  undefined8 uVar3;
  char *pcVar4;
  char cVar5;
  byte bVar6;
  undefined8 *puVar7;
  char *pcVar8;
  char *pcVar9;
  ulonglong uVar10;
  undefined4 *puVar11;
  undefined *puVar12;
  char *pcVar13;
  longlong lVar14;
  longlong unaff_GS_OFFSET;
  undefined1 auStack_88 [32];
  undefined1 uStack_68;
  undefined8 uStack_60;
  undefined4 *puStack_58;
  undefined4 uStack_50;
  undefined4 uStack_4c;
  undefined4 uStack_48;
  undefined4 uStack_44;
  undefined4 uStack_40;
  undefined4 uStack_3c;
  undefined4 uStack_38;
  undefined4 uStack_34;
  undefined *puStack_30;
  
                    /* 0x35c680  1055  lex_init_file */
  lVar14 = *(longlong *)(param_1 + 0x118);
  while (lVar14 != 0) {
    if (*(longlong *)(param_1 + 0x128) != 0) {
      puStack_30 = &UNK_10035c6b5;
      qfclose();
    }
    puStack_30 = &UNK_10035c6c1;
    func_0x0001003afc60(*(undefined8 *)(param_1 + 0x130));
    *(undefined8 *)(param_1 + 0x130) = 0;
    lVar14 = *(longlong *)(param_1 + 0x118);
    lVar2 = *(longlong *)(param_1 + 0x110) + lVar14 * 0x28;
    *(undefined8 *)(param_1 + 0x128) =
         *(undefined8 *)(*(longlong *)(param_1 + 0x110) + -0x20 + lVar14 * 0x28);
    *(undefined4 *)(param_1 + 0x138) = *(undefined4 *)(lVar2 + -8);
    *(undefined8 *)(param_1 + 0x130) = *(undefined8 *)(lVar2 + -0x28);
    *(undefined1 *)(param_1 + 0x98) = *(undefined1 *)(lVar2 + -4);
    *(undefined8 *)(param_1 + 0xe0) = *(undefined8 *)(lVar2 + -0x18);
    *(undefined8 *)(param_1 + 0xe8) = *(undefined8 *)(lVar2 + -0x10);
    if (lVar14 == 0) break;
    lVar14 = lVar14 + -1;
    *(longlong *)(param_1 + 0x118) = lVar14;
  }
  *(longlong *)(param_1 + 0xe8) = param_1;
  *(code **)(param_1 + 0xe0) = FUN_100357970;
  *(undefined4 *)(param_1 + 0x138) = 0;
  *(undefined1 *)(param_1 + 0x158) = 0;
  *(undefined1 *)(param_1 + 0x98) = 0;
  *(undefined8 *)(param_1 + 0x160) = 0;
  *(undefined4 *)(param_1 + 0x15c) = 0;
  if (param_2 == 0) {
    puStack_30 = &UNK_10035c77b;
    func_0x0001003b4090(1);
    puStack_30 = &UNK_10035c781;
    puVar11 = (undefined4 *)_errno();
    *puVar11 = 2;
  }
  puStack_30 = &UNK_10035c793;
  func_0x0001003afc60(*(undefined8 *)(param_1 + 0x130));
  puStack_30 = &UNK_10035c79b;
  lVar14 = qstrdup(param_2);
  *(longlong *)(param_1 + 0x130) = lVar14;
  if (lVar14 == 0) {
code_r0x00010035c7a7:
    return (ulonglong)
           *(uint *)(*(longlong *)
                      (*(longlong *)(unaff_GS_OFFSET + 0x58) + (ulonglong)__tls_index * 8) + 0x108);
  }
  puStack_30 = &UNK_10035c7c3;
  lVar14 = fopenRT(lVar14);
  *(longlong *)(param_1 + 0x128) = lVar14;
  if (lVar14 == 0) goto code_r0x00010035c7a7;
  if (*(char *)(param_1 + 0x2d0) == '\0') {
    return 0;
  }
  puStack_30 = (undefined *)(_DAT_101fb7140 ^ (ulonglong)auStack_88);
  FUN_10035c080();
  *(undefined1 *)(param_1 + 0x2d0) = 0;
  if (*(longlong *)(param_1 + 0x288) == 0) {
    puVar11 = (undefined4 *)FUN_1015ef998(0x40);
    puStack_58 = puVar11;
    if (puVar11 == (undefined4 *)0x0) {
      puVar11 = (undefined4 *)0x0;
    }
    else {
      *puVar11 = 0;
      *(undefined8 *)(puVar11 + 2) = 0;
      *(undefined8 *)(puVar11 + 4) = 0;
      lVar14 = FUN_1015ef998(0x50);
      *(longlong *)lVar14 = lVar14;
      *(longlong *)(lVar14 + 8) = lVar14;
      *(longlong *)(puVar11 + 2) = lVar14;
      *(undefined8 *)(puVar11 + 6) = 0;
      *(undefined8 *)(puVar11 + 8) = 0;
      *(undefined8 *)(puVar11 + 10) = 0;
      *(undefined8 *)(puVar11 + 0xc) = 7;
      *(undefined8 *)(puVar11 + 0xe) = 8;
      *puVar11 = 0x3f800000;
      uVar3 = *(undefined8 *)(puVar11 + 2);
      if ((ulonglong)(*(longlong *)(puVar11 + 8) >> 3) < 0x10) {
        puVar7 = (undefined8 *)FUN_1015ef998(0x80);
        if (*(longlong *)(puVar11 + 10) - *(longlong *)(puVar11 + 6) >> 3 != 0) {
          FUN_1000693e0(puVar11 + 6);
        }
        *(undefined8 **)(puVar11 + 6) = puVar7;
        puVar1 = puVar7 + 0x10;
        *(undefined8 **)(puVar11 + 8) = puVar1;
        *(undefined8 **)(puVar11 + 10) = puVar1;
        for (; puVar7 != puVar1; puVar7 = puVar7 + 1) {
          *puVar7 = uVar3;
        }
      }
      else {
        uVar10 = *(longlong *)(puVar11 + 8) + 7U >> 3;
        if (uVar10 != 0) {
          puVar7 = (undefined8 *)0x0;
          for (; uVar10 != 0; uVar10 = uVar10 - 1) {
            *puVar7 = uVar3;
            puVar7 = puVar7 + 1;
          }
        }
      }
    }
    *(undefined4 **)(param_1 + 0x288) = puVar11;
  }
  cVar5 = FUN_10035abd0(param_1,&UNK_1019c10b0);
  if (cVar5 != '\0') {
    if (cRam0000000101f6c590 == '\0') goto code_r0x000100358cf6;
    cVar5 = FUN_10035abd0(param_1,&UNK_1019c11f0);
    if (cVar5 != '\0') {
      if (cRam0000000101f6c590 != '\0') {
        if (uRam0000000101f6ce50 == 0xffffffff) {
          bVar6 = (*_callui)(0x35);
          uRam0000000101f6ce50 = (uint)bVar6;
          (*_callui)(0x34,0x101fe5af8,0x20);
        }
        if (uRam0000000101f6ce50 == 0) {
          puVar12 = &UNK_1019c1268;
        }
        else {
          uStack_60 = 0;
          uStack_68 = 0;
          FUN_100355510(param_1,&UNK_1019c1258,&UNK_101990d98,0);
          puVar12 = &UNK_1019c1260;
        }
        uStack_60 = 0;
        uStack_68 = 0;
        FUN_100355510(param_1,puVar12,&UNK_101990d98,0);
        uStack_60 = 0;
        uStack_68 = 0;
        FUN_100355510(param_1,&UNK_1019c1270,0x101fe5af8,0);
        uStack_50 = uRam0000000101fe5af8;
        uStack_4c = uRam0000000101fe5afc;
        uStack_48 = uRam0000000101fe5b00;
        uStack_44 = uRam0000000101fe5b04;
        uStack_40 = uRam0000000101fe5b08;
        uStack_3c = uRam0000000101fe5b0c;
        uStack_38 = uRam0000000101fe5b10;
        uStack_34 = uRam0000000101fe5b14;
        pcVar8 = (char *)func_0x0001015f0dd2(&uStack_50,0x2e);
        if (pcVar8 != (char *)0x0) {
          pcVar4 = pcVar8;
          pcVar13 = pcVar8 + 1;
          do {
            pcVar9 = pcVar4;
            cVar5 = *pcVar13;
            pcVar13 = pcVar13 + 1;
            *pcVar9 = cVar5;
            pcVar4 = pcVar9 + 1;
          } while (cVar5 != '\0');
          if (pcVar13 + (-1 - (longlong)(pcVar8 + 1)) < (char *)0x2) {
            *pcVar9 = '0';
            pcVar9[1] = '\0';
          }
        }
        uStack_60 = 0;
        uStack_68 = 0;
        FUN_100355510(param_1,&UNK_1019c1280,&uStack_50,0);
      }
      goto code_r0x000100358cf6;
    }
  }
  get_qerrno();
code_r0x000100358cf6:
  uVar10 = FUN_1015efaf0((ulonglong)puStack_30 ^ (ulonglong)auStack_88);
  return uVar10;
}

