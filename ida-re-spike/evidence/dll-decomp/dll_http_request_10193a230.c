// requested: http_request
// resolved: http_request @ 10193a230


/* WARNING: Removing unreachable block (ram,0x00010193a35d) */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void http_request(longlong *param_1)

{
  uint *puVar1;
  longlong *plVar2;
  longlong lVar3;
  longlong lVar4;
  code *pcVar5;
  undefined8 uVar6;
  bool bVar7;
  undefined *puVar8;
  ulonglong uVar9;
  undefined1 *puVar10;
  char cVar11;
  int iVar12;
  uint uVar13;
  undefined4 uVar14;
  longlong lVar15;
  undefined8 uVar16;
  ulonglong uVar17;
  ulonglong uVar18;
  int iVar19;
  undefined *puVar20;
  undefined2 uVar21;
  undefined1 *puVar22;
  longlong lVar23;
  longlong lVar24;
  char cVar25;
  longlong *plVar26;
  bool bVar27;
  undefined8 uStackX_8;
  undefined1 uStack0000000000000028;
  undefined1 uStack0000000000000030;
  undefined1 uStack000000000000003c;
  undefined1 uStack0000000000000040;
  undefined1 uStack0000000000000050;
  undefined *puStack_24d8;
  longlong lStack_24d0;
  undefined8 uStack_24c8;
  undefined *puStack_24c0;
  ulonglong uStack_24b8;
  longlong lStack_24b0;
  longlong lStack_24a8;
  longlong lStack_24a0;
  longlong lStack_2498;
  longlong lStack_2490;
  longlong lStack_2488;
  longlong lStack_2480;
  undefined4 uStack_2478;
  undefined8 uStack_2474;
  undefined8 uStack_246c;
  undefined8 uStack_2464;
  undefined8 uStack_245c;
  undefined8 uStack_2454;
  int iStack_244c;
  undefined8 uStack_2448;
  undefined1 auStack_2438 [4096];
  undefined1 auStack_1438 [1024];
  undefined1 auStack_1038 [4096];
  ulonglong uStack_38;
  undefined8 uStack_30;
  
                    /* 0x193a230  897  http_request */
  uStack_30 = &UNK_10193a25a;
  lVar15 = FUN_1015f0350();
  lVar15 = -lVar15;
  uStack_38 = _DAT_101fb7140 ^ (ulonglong)(auStack_1038 + lVar15 + 0x1010);
  *(longlong **)(&uStack0000000000000040 + lVar15) = param_1;
  puVar22 = auStack_1038 + lVar15 + 0x1010;
  if ((param_1 == (longlong *)0x0) || (puVar22 = auStack_1038 + lVar15 + 0x1010, *param_1 != 0x68))
  goto code_r0x00010193ae53;
  *(undefined **)((longlong)&uStack_30 + lVar15) = &UNK_10193a291;
  iVar12 = InternetAttemptConnect(0);
  if (iVar12 != 0) {
    lVar23 = param_1[0xc];
    lVar24 = param_1[0xb];
    *(undefined **)((longlong)&uStack_30 + lVar15) = &UNK_10193a2a2;
    FUN_101939580(lVar24,lVar23);
    puVar22 = auStack_1038 + lVar15 + 0x1010;
    goto code_r0x00010193ae53;
  }
  *(undefined8 *)((longlong)register0x00000020 + lVar15 + 0x20) = 0;
  *(undefined8 *)(&uStack0000000000000028 + lVar15) = 0;
  *(undefined8 *)(&uStack0000000000000030 + lVar15) = 0;
  puStack_24d8 = (undefined *)0x0;
  lStack_24d0 = 0;
  uStack_24c8 = 0;
  bVar27 = false;
  lStack_24a0 = 0;
  lStack_24a8 = 0;
  lVar23 = 0;
  lStack_24b0 = -1;
  uVar21 = 0x1bb;
  if (*(short *)((longlong)param_1 + 0xc) != -1) {
    uVar21 = *(undefined2 *)((longlong)param_1 + 0xc);
  }
  lVar24 = param_1[2];
  puVar20 = (undefined *)param_1[3];
  plVar2 = (longlong *)param_1[5];
  lStack_2480 = param_1[6];
  lStack_2490 = param_1[7];
  lStack_2488 = param_1[8];
  lStack_2498 = param_1[9];
  lVar3 = param_1[10];
  lVar4 = *(longlong *)(&uStack0000000000000040 + lVar15);
  puVar22 = *(undefined1 **)(lVar4 + 0x58);
  *(undefined1 **)(&uStack0000000000000050 + lVar15) = puVar22;
  uStack_24b8 = *(ulonglong *)(lVar4 + 0x60);
  uVar13 = *(uint *)(lVar4 + 8);
  *(uint *)(&uStack000000000000003c + lVar15) = uVar13;
  *puVar22 = 0;
  *(undefined1 *)((longlong)register0x00000020 + lVar15 + 0x18) = 0;
  uVar13 = uVar13 & 0xf;
  if (uVar13 == 1) {
    puStack_24c0 = &UNK_101e2611c;
  }
  else {
    if (uVar13 != 2) {
      lStack_24a0 = 0;
      lStack_24a8 = 0;
      lStack_24b0 = -1;
      lStack_24d0 = 0;
      uStack_24c8 = 0;
      puStack_24d8 = (undefined *)0x0;
      puVar22 = auStack_1038 + lVar15 + 0x1010;
      if (*(longlong *)((longlong)register0x00000020 + lVar15 + 0x20) != 0) {
        *(undefined8 *)(&uStack0000000000000028 + lVar15) = 0;
        *(undefined **)((longlong)&uStack_30 + lVar15) = &UNK_10193a385;
        func_0x0001003afc60();
        puVar22 = auStack_1038 + lVar15 + 0x1010;
      }
      goto code_r0x00010193ae53;
    }
    puStack_24c0 = &UNK_101e26114;
    *(undefined1 *)((longlong)register0x00000020 + lVar15 + 0x18) = 1;
  }
  pcVar5 = (code *)*_UNK_101e2c110;
  *(undefined **)((longlong)&uStack_30 + lVar15) = &UNK_10193a3bc;
  cVar11 = (*pcVar5)(0x1b);
  lVar4 = lStack_2490;
  puVar22 = auStack_1038 + lVar15 + 0x1010;
  if (cVar11 != '\0') goto code_r0x00010193ad5b;
  puVar10 = auStack_1038 + lVar15 + 0x1010;
  if ((*(char *)((longlong)register0x00000020 + lVar15 + 0x18) == '\0') ||
     (puVar10 = auStack_1038 + lVar15 + 0x1010, lStack_2490 == 0)) {
code_r0x00010193a428:
    puVar22 = puVar10;
    lVar15 = lStack_2498;
    *(longlong *)(puVar22 + 0x20) = lVar3;
    *(undefined **)(puVar22 + -8) = &UNK_10193a44c;
    qsnprintf(auStack_1438,0x400,&UNK_101e260e8,lStack_2498);
    *(undefined4 *)(puVar22 + 0x20) = 0;
    *(undefined **)(puVar22 + -8) = &UNK_10193a465;
    lStack_24a0 = InternetOpenA(auStack_1438,0,0,0);
    if (lStack_24a0 == 0) goto code_r0x00010193ad86;
    pcVar5 = (code *)*_UNK_101e2c110;
    *(undefined **)(puVar22 + -8) = &UNK_10193a483;
    cVar11 = (*pcVar5)(0x1b);
    if (cVar11 == '\0') {
      puVar1 = (uint *)(puVar22 + 100);
      *puVar1 = *puVar1 & 0x10;
      if ((*puVar1 != 0) && (*(short *)(*(longlong *)(puVar22 + 0x68) + 0xc) == -1)) {
        uVar21 = 0x50;
      }
      *(undefined8 *)(puVar22 + 0x38) = 0;
      *(undefined4 *)(puVar22 + 0x30) = 0;
      *(undefined4 *)(puVar22 + 0x28) = 3;
      *(undefined8 *)(puVar22 + 0x20) = 0;
      *(undefined **)(puVar22 + -8) = &UNK_10193a4da;
      lStack_24a8 = InternetConnectA(lStack_24a0,lVar24,uVar21,&UNK_10198f3cf);
      if (lStack_24a8 == 0) goto code_r0x00010193ad86;
      pcVar5 = (code *)*_UNK_101e2c110;
      *(undefined **)(puVar22 + -8) = &UNK_10193a4f8;
      cVar11 = (*pcVar5)(0x1b);
      if (cVar11 != '\0') goto code_r0x00010193ad5b;
      cVar25 = puVar22[0x40];
      if (cVar25 == '\0') {
        if (puVar20 == (undefined *)0x0) {
code_r0x00010193a57c:
          lVar15 = 0;
          *(undefined8 *)(puVar22 + 0x50) = 0;
        }
        else {
          *(undefined **)(puVar22 + -8) = &UNK_10193a522;
          lVar15 = func_0x0001015f0e20(puVar20);
          if (lVar15 == 0) goto code_r0x00010193a57c;
          uVar17 = lVar15 + 1;
          if (*(ulonglong *)(puVar22 + 0x58) < uVar17) {
            *(undefined **)(puVar22 + -8) = &UNK_10193a54d;
            uVar16 = qvector_reserve(puVar22 + 0x48,*(undefined8 *)(puVar22 + 0x48),uVar17,1);
            *(undefined8 *)(puVar22 + 0x48) = uVar16;
          }
          else {
            uVar16 = *(undefined8 *)(puVar22 + 0x48);
          }
          *(ulonglong *)(puVar22 + 0x50) = uVar17;
          *(undefined **)(puVar22 + -8) = &UNK_10193a56c;
          func_0x0001015f0dc6(uVar16,puVar20,lVar15);
          *(undefined1 *)(lVar15 + *(longlong *)(puVar22 + 0x48)) = 0;
          lVar15 = *(longlong *)(puVar22 + 0x50);
        }
        lVar23 = lVar15 + -1;
        if (lVar15 == 0) {
          lVar23 = 0;
        }
        uVar17 = lVar23 + 2;
        if (*(ulonglong *)(puVar22 + 0x58) < uVar17) {
          *(undefined **)(puVar22 + -8) = &UNK_10193a5b6;
          lVar15 = qvector_reserve(puVar22 + 0x48,*(undefined8 *)(puVar22 + 0x48),uVar17,1);
          *(longlong *)(puVar22 + 0x48) = lVar15;
        }
        else {
          lVar15 = *(longlong *)(puVar22 + 0x48);
        }
        *(ulonglong *)(puVar22 + 0x50) = uVar17;
        *(undefined1 *)(lVar23 + lVar15) = 0x3f;
        *(undefined1 *)(lVar23 + 1 + *(longlong *)(puVar22 + 0x48)) = 0;
        bVar7 = true;
        plVar26 = plVar2;
        if (*plVar2 != 0) {
          do {
            if (!bVar7) {
              lVar15 = *(longlong *)(puVar22 + 0x50) + -1;
              if (*(longlong *)(puVar22 + 0x50) == 0) {
                lVar15 = 0;
              }
              uVar17 = lVar15 + 2;
              if (*(ulonglong *)(puVar22 + 0x58) < uVar17) {
                *(undefined **)(puVar22 + -8) = &UNK_10193a61f;
                lVar23 = qvector_reserve(puVar22 + 0x48,*(undefined8 *)(puVar22 + 0x48),uVar17,1);
                *(longlong *)(puVar22 + 0x48) = lVar23;
              }
              else {
                lVar23 = *(longlong *)(puVar22 + 0x48);
              }
              *(ulonglong *)(puVar22 + 0x50) = uVar17;
              *(undefined1 *)(lVar23 + lVar15) = 0x26;
              *(undefined1 *)(*(longlong *)(puVar22 + 0x48) + 1 + lVar15) = 0;
            }
            lVar15 = *plVar26;
            *(undefined **)(puVar22 + -8) = &UNK_10193a64b;
            FUN_1019393a0(puVar22 + 0x48,lVar15);
            lVar15 = *(longlong *)(puVar22 + 0x50) + -1;
            if (*(longlong *)(puVar22 + 0x50) == 0) {
              lVar15 = 0;
            }
            uVar17 = lVar15 + 2;
            if (*(ulonglong *)(puVar22 + 0x58) < uVar17) {
              *(undefined **)(puVar22 + -8) = &UNK_10193a67e;
              lVar23 = qvector_reserve(puVar22 + 0x48,*(undefined8 *)(puVar22 + 0x48),uVar17,1);
              *(longlong *)(puVar22 + 0x48) = lVar23;
            }
            else {
              lVar23 = *(longlong *)(puVar22 + 0x48);
            }
            *(ulonglong *)(puVar22 + 0x50) = uVar17;
            *(undefined1 *)(lVar23 + lVar15) = 0x3d;
            *(undefined1 *)(*(longlong *)(puVar22 + 0x48) + 1 + lVar15) = 0;
            lVar15 = plVar26[1];
            *(undefined **)(puVar22 + -8) = &UNK_10193a6ab;
            FUN_1019393a0(puVar22 + 0x48,lVar15);
            bVar7 = false;
            plVar26 = plVar26 + 2;
          } while (*plVar26 != 0);
          cVar25 = puVar22[0x40];
        }
        puVar20 = &UNK_10198c24b;
        if (*(longlong *)(puVar22 + 0x50) != 0) {
          puVar20 = *(undefined **)(puVar22 + 0x48);
        }
        lVar15 = lStack_2498;
      }
      puVar8 = puStack_24c0;
      uVar14 = 0x84acc200;
      if (*(int *)(puVar22 + 100) != 0) {
        uVar14 = 0x842cc200;
      }
      if ((*_UNK_101e2c118 & 0x100000) != 0) {
        *(undefined **)(puVar22 + -8) = &UNK_10193a70e;
        FUN_10004bc80(&UNK_101e26060,puStack_24c0,lVar15);
        *(undefined **)(puVar22 + -8) = &UNK_10193a71d;
        FUN_10004bc80(&UNK_10198f5c8,puVar20);
        *(undefined **)(puVar22 + -8) = &UNK_10193a72b;
        FUN_10004bc80(&UNK_101e26120,uVar14);
      }
      *(undefined8 *)(puVar22 + 0x38) = 0;
      *(undefined4 *)(puVar22 + 0x30) = uVar14;
      *(undefined8 *)(puVar22 + 0x28) = 0;
      *(undefined8 *)(puVar22 + 0x20) = 0;
      *(undefined **)(puVar22 + -8) = &UNK_10193a759;
      lVar23 = HttpOpenRequestA(lStack_24a8,puVar8,puVar20,0);
      if (lVar23 == 0) goto code_r0x00010193ad5b;
      pcVar5 = (code *)*_UNK_101e2c110;
      *(undefined **)(puVar22 + -8) = &UNK_10193a779;
      cVar11 = (*pcVar5)(0x1b);
      lVar15 = *(longlong *)(puVar22 + 0x68);
      if (cVar11 != '\0') goto code_r0x00010193ad60;
      plVar26 = *(longlong **)(lVar15 + 0x20);
      if (plVar26 != (longlong *)0x0) {
        lVar24 = *plVar26;
        while (lVar24 != 0) {
          *(longlong *)(puVar22 + 0x20) = plVar26[1];
          *(undefined **)(puVar22 + -8) = &UNK_10193a7c1;
          qsnprintf(auStack_2438,0x1000,&UNK_101990938,lVar24);
          *(undefined **)(puVar22 + -8) = &UNK_10193a7ca;
          uVar14 = func_0x0001015f0e20(auStack_2438);
          *(undefined **)(puVar22 + -8) = &UNK_10193a7dd;
          iVar12 = HttpAddRequestHeadersA(lVar23,auStack_2438,uVar14,0);
          bVar27 = iVar12 != 0;
          if (iVar12 == 0) goto code_r0x00010193ad81;
          plVar26 = plVar26 + 2;
          lVar24 = *plVar26;
        }
      }
      if (cVar25 != '\0') {
        *(undefined **)(puVar22 + -8) = &UNK_10193a81c;
        qsnprintf(auStack_2438,0x1000,&UNK_101e26138,&UNK_101e260f8);
        if ((*_UNK_101e2c118 & 0x100000) != 0) {
          *(undefined **)(puVar22 + -8) = &UNK_10193a83b;
          FUN_10004bc80(&UNK_10198f5c8,auStack_2438);
        }
        *(undefined **)(puVar22 + -8) = &UNK_10193a844;
        uVar14 = func_0x0001015f0e20(auStack_2438);
        *(undefined **)(puVar22 + -8) = &UNK_10193a857;
        iVar12 = HttpAddRequestHeadersA(lVar23,auStack_2438,uVar14,0);
        bVar27 = iVar12 != 0;
        if (iVar12 != 0) {
          lVar24 = *plVar2;
          lVar3 = lStack_2490;
          while (lStack_2490 = lVar3, lVar24 != 0) {
            *(longlong *)(puVar22 + 0x20) = plVar2[1];
            *(undefined **)(puVar22 + -8) = &UNK_10193a895;
            FUN_10002b590(puVar22 + 0x48,&UNK_101e26170,&UNK_101e260f8,lVar24);
            plVar2 = plVar2 + 2;
            lVar3 = lStack_2490;
            lVar24 = *plVar2;
          }
          if (lVar3 == 0) {
            *(undefined **)(puVar22 + -8) = &UNK_10193a90e;
            FUN_10002cc20(&puStack_24d8,&UNK_101e26260,&UNK_101e260f8);
            iVar12 = 0;
            *(undefined4 *)(puVar22 + 0x44) = 0;
          }
          else {
            *(undefined **)(puVar22 + -8) = &UNK_10193a8b5;
            uVar16 = func_0x0001003b49f0(lStack_2488);
            *(undefined8 *)(puVar22 + 0x20) = uVar16;
            *(undefined **)(puVar22 + -8) = &UNK_10193a8d6;
            FUN_10002b590(puVar22 + 0x48,&UNK_101e261e0,&UNK_101e260f8,lStack_2480);
            *(undefined **)(puVar22 + -8) = &UNK_10193a8ed;
            FUN_10002cc20(&puStack_24d8,&UNK_101e26250,&UNK_101e260f8);
            iVar12 = *(int *)(puVar22 + 0x44);
          }
          uStack_2474 = 0;
          uStack_246c = 0;
          uStack_2464 = 0;
          uStack_245c = 0;
          uStack_2454 = 0;
          uStack_2448 = 0;
          uStack_2478 = 0x38;
          iVar19 = (int)*(longlong *)(puVar22 + 0x50) + -1;
          if (*(longlong *)(puVar22 + 0x50) == 0) {
            iVar19 = 0;
          }
          iStack_244c = (int)lStack_24d0 + -1;
          if (lStack_24d0 == 0) {
            iStack_244c = 0;
          }
          iStack_244c = iStack_244c + iVar12 + iVar19;
          *(undefined8 *)(puVar22 + 0x20) = 0;
          *(undefined **)(puVar22 + -8) = &UNK_10193a979;
          iVar12 = HttpSendRequestExA(lVar23,&uStack_2478,0,8);
          bVar27 = iVar12 != 0;
          if (iVar12 == 0) goto code_r0x00010193ad81;
          pcVar5 = (code *)*_UNK_101e2c110;
          *(undefined **)(puVar22 + -8) = &UNK_10193a998;
          cVar11 = (*pcVar5)(0x1b);
          if (cVar11 == '\0') {
            if ((*_UNK_101e2c118 & 0x100000) != 0) {
              *(undefined **)(puVar22 + -8) = &UNK_10193a9c3;
              FUN_10004bc80(&UNK_10198f5c8,*(undefined8 *)(puVar22 + 0x48));
            }
            lVar4 = *(longlong *)(puVar22 + 0x50);
            lVar24 = lVar4 + -1;
            if (lVar4 == 0) {
              lVar24 = 0;
            }
            puVar20 = &UNK_10198c24b;
            if (lVar4 != 0) {
              puVar20 = *(undefined **)(puVar22 + 0x48);
            }
            *(undefined **)(puVar22 + -8) = &UNK_10193a9f1;
            iVar12 = InternetWriteFile(lVar23,puVar20,lVar24,puVar22 + 0x60);
            lVar24 = lStack_24b0;
            if ((iVar12 != 0) && (*(int *)(puVar22 + 0x60) != 0)) {
              bVar27 = true;
              if ((lVar3 != 0) &&
                 (*(undefined4 *)(puVar22 + 0x60) = 0, *(int *)(puVar22 + 0x44) != 0)) {
                do {
                  pcVar5 = (code *)*_UNK_101e2c110;
                  *(undefined **)(puVar22 + -8) = &UNK_10193aa41;
                  cVar11 = (*pcVar5)(0x1b);
                  if (cVar11 != '\0') goto code_r0x00010193ad60;
                  *(undefined8 *)(puVar22 + 0x20) = 0;
                  *(undefined **)(puVar22 + -8) = &UNK_10193aa69;
                  iVar12 = ReadFile(lVar24,auStack_1038,0x1000,puVar22 + 100);
                  bVar27 = iVar12 != 0;
                  if (iVar12 == 0) goto code_r0x00010193ad81;
                  pcVar5 = (code *)*_UNK_101e2c110;
                  *(undefined **)(puVar22 + -8) = &UNK_10193aa88;
                  cVar11 = (*pcVar5)(0x1b);
                  if (cVar11 != '\0') goto code_r0x00010193ad60;
                  *(undefined **)(puVar22 + -8) = &UNK_10193aaaa;
                  iVar12 = InternetWriteFile(lVar23,auStack_1038,*(undefined4 *)(puVar22 + 100),
                                             puVar22 + 0x68);
                  bVar27 = iVar12 != 0;
                  if (iVar12 == 0) goto code_r0x00010193ad81;
                  iVar12 = *(int *)(puVar22 + 0x60);
                  *(int *)(puVar22 + 0x60) = iVar12 + *(int *)(puVar22 + 0x68);
                } while ((uint)(iVar12 + *(int *)(puVar22 + 0x68)) < *(uint *)(puVar22 + 0x44));
              }
              lVar24 = lStack_24d0 + -1;
              if (lStack_24d0 == 0) {
                lVar24 = 0;
                puVar20 = &UNK_10198c24b;
              }
              else {
                puVar20 = puStack_24d8;
              }
              *(undefined **)(puVar22 + -8) = &UNK_10193aaf3;
              iVar12 = InternetWriteFile(lVar23,puVar20,lVar24,puVar22 + 0x60);
              if ((iVar12 != 0) && (*(int *)(puVar22 + 0x60) != 0)) {
                bVar27 = true;
                pcVar5 = (code *)*_UNK_101e2c110;
                *(undefined **)(puVar22 + -8) = &UNK_10193ab12;
                cVar11 = (*pcVar5)(0x1b);
                if (cVar11 == '\0') {
                  *(undefined **)(puVar22 + -8) = &UNK_10193ab31;
                  iVar12 = HttpEndRequestA(lVar23,0,8,0);
                  goto code_r0x00010193ab5c;
                }
                goto code_r0x00010193ad60;
              }
            }
code_r0x00010193ab3b:
            bVar27 = false;
            goto code_r0x00010193ad86;
          }
          goto code_r0x00010193ad60;
        }
        goto code_r0x00010193ad81;
      }
      *(undefined4 *)(puVar22 + 0x20) = 0;
      *(undefined **)(puVar22 + -8) = &UNK_10193ab5c;
      iVar12 = HttpSendRequestA(lVar23,0,0,0);
code_r0x00010193ab5c:
      bVar27 = iVar12 != 0;
      if (iVar12 == 0) goto code_r0x00010193ad81;
      pcVar5 = (code *)*_UNK_101e2c110;
      *(undefined **)(puVar22 + -8) = &UNK_10193ab7b;
      cVar11 = (*pcVar5)(0x1b);
      if (cVar11 != '\0') goto code_r0x00010193ad60;
      *(undefined4 *)(puVar22 + 0x44) = 0x1000;
      *(undefined4 *)(puVar22 + 0x70) = 0;
      *(undefined1 **)(puVar22 + 0x20) = puVar22 + 0x70;
      *(undefined **)(puVar22 + -8) = &UNK_10193abb4;
      iVar12 = HttpQueryInfoA(lVar23,0x16,auStack_2438,puVar22 + 0x44);
      bVar27 = iVar12 != 0;
      if ((*_UNK_101e2c118 & 0x100000) != 0) {
        *(undefined **)(puVar22 + -8) = &UNK_10193abe0;
        FUN_10004bc80(&UNK_101e26270,bVar27,*(undefined4 *)(puVar22 + 0x44));
      }
      if (iVar12 == 0) goto code_r0x00010193ad81;
      *(undefined4 *)(puVar22 + 0x44) = 0x1000;
      *(undefined4 *)(puVar22 + 0x70) = 0;
      *(undefined1 **)(puVar22 + 0x20) = puVar22 + 0x70;
      *(undefined **)(puVar22 + -8) = &UNK_10193ac16;
      iVar12 = HttpQueryInfoA(lVar23,0x13,auStack_2438,puVar22 + 0x44);
      bVar27 = iVar12 != 0;
      if ((*_UNK_101e2c118 & 0x100000) != 0) {
        *(undefined **)(puVar22 + -8) = &UNK_10193ac41;
        FUN_10004bc80(&UNK_101e262b0,bVar27,auStack_2438);
      }
      if ((iVar12 == 0) || (uVar13 = *(uint *)(puVar22 + 0x44), 0xfff < uVar13))
      goto code_r0x00010193ab3b;
      if (0xfff < (ulonglong)uVar13) {
code_r0x00010193ae83:
        *(undefined **)(puVar22 + -8) = &UNK_10193ae88;
        FUN_1015f04b0();
        pcVar5 = (code *)swi(3);
        (*pcVar5)();
        return;
      }
      auStack_2438[uVar13] = 0;
      *(undefined **)(puVar22 + -8) = &UNK_10193ac79;
      iVar12 = func_0x0001015f0e32(auStack_2438,&UNK_101bab2fc);
      if (iVar12 == 0) {
        pcVar5 = (code *)*_UNK_101e2c110;
        *(undefined **)(puVar22 + -8) = &UNK_10193acb2;
        cVar11 = (*pcVar5)(0x1b);
        if (cVar11 != '\0') goto code_r0x00010193ad60;
        *(undefined **)(puVar22 + -8) = &UNK_10193acd5;
        iVar12 = InternetReadFile(lVar23,auStack_2438,0xfff,puVar22 + 0x44);
        uVar17 = (ulonglong)*(uint *)(puVar22 + 0x44);
        if ((iVar12 == 0) || (0xfff < *(uint *)(puVar22 + 0x44))) {
          bVar27 = false;
        }
        else {
          bVar27 = true;
        }
        if ((*_UNK_101e2c118 & 0x100000) != 0) {
          *(undefined **)(puVar22 + -8) = &UNK_10193ad0f;
          FUN_10004bc80(&UNK_101e26308,bVar27,uVar17);
          uVar17 = (ulonglong)*(uint *)(puVar22 + 0x44);
        }
        uVar9 = uStack_24b8;
        if (bVar27 == false) goto code_r0x00010193ad86;
        if (0xfff < uVar17) goto code_r0x00010193ae83;
        auStack_2438[uVar17] = 0;
        uVar18 = (ulonglong)((int)uVar17 + 1);
        uVar17 = uStack_24b8;
        if (uVar18 <= uStack_24b8) {
          uVar17 = uVar18;
        }
        uVar16 = *(undefined8 *)(puVar22 + 0x78);
        *(undefined **)(puVar22 + -8) = &UNK_10193ad4c;
        func_0x0001015f0de4(uVar16,auStack_2438,uVar17);
        if (*(uint *)(puVar22 + 0x44) < uVar9) {
          *(ulonglong *)(lVar15 + 0x60) = (ulonglong)*(uint *)(puVar22 + 0x44);
        }
      }
      else {
        bVar27 = false;
        uVar16 = *(undefined8 *)(puVar22 + 0x78);
        *(undefined **)(puVar22 + -8) = &UNK_10193ac9c;
        qsnprintf(uVar16,uStack_24b8,&UNK_101e262e0,auStack_2438);
      }
    }
    else {
code_r0x00010193ad5b:
      lVar15 = *(longlong *)(puVar22 + 0x68);
code_r0x00010193ad60:
      if (cVar11 == '\0') {
code_r0x00010193ad81:
        if (bVar27 == false) goto code_r0x00010193ad86;
        uVar16 = *(undefined8 *)(puVar22 + 0x78);
      }
      else {
        uVar6 = *(undefined8 *)(lVar15 + 0x60);
        uVar16 = *(undefined8 *)(puVar22 + 0x78);
        *(undefined **)(puVar22 + -8) = &UNK_10193ad7c;
        qstrncpy(uVar16,&UNK_101e26328,uVar6);
        bVar27 = false;
      }
    }
  }
  else {
    *(undefined8 *)((longlong)&uStackX_8 + lVar15) = 0;
    *(undefined4 *)((longlong)register0x00000020 + lVar15) = 0x80;
    *(undefined4 *)(auStack_1038 + lVar15 + 0x1030) = 3;
    *(undefined **)((longlong)&uStack_30 + lVar15) = &UNK_10193a403;
    lStack_24b0 = CreateFileA(lVar4,0x80000000,1,0);
    puVar22 = auStack_1038 + lVar15 + 0x1010;
    if (lStack_24b0 != -1) {
      *(undefined **)((longlong)&uStack_30 + lVar15) = &UNK_10193a41c;
      iVar12 = GetFileSize(lStack_24b0,0);
      puVar22 = auStack_1038 + lVar15 + 0x1010;
      *(int *)((longlong)register0x00000020 + lVar15 + 0x1c) = iVar12;
      puVar10 = auStack_1038 + lVar15 + 0x1010;
      if (iVar12 != 0) goto code_r0x00010193a428;
    }
code_r0x00010193ad86:
    uVar16 = *(undefined8 *)(puVar22 + 0x78);
    *(undefined **)(puVar22 + -8) = &UNK_10193ad97;
    FUN_101939580(uVar16,uStack_24b8);
  }
  if (lStack_24b0 != -1) {
    *(undefined **)(puVar22 + -8) = &UNK_10193adb1;
    CloseHandle(lStack_24b0);
  }
  if (lVar23 != 0) {
    *(undefined **)(puVar22 + -8) = &UNK_10193adbf;
    InternetCloseHandle(lVar23);
  }
  if (lStack_24a8 != 0) {
    *(undefined **)(puVar22 + -8) = &UNK_10193add1;
    InternetCloseHandle(lStack_24a8);
  }
  if (lStack_24a0 != 0) {
    *(undefined **)(puVar22 + -8) = &UNK_10193ade3;
    InternetCloseHandle(lStack_24a0);
  }
  if ((*_UNK_101e2c118 & 0x100000) != 0) {
    puVar20 = &UNK_10199f4b4;
    if (bVar27 != false) {
      puVar20 = &UNK_101d67584;
    }
    *(undefined **)(puVar22 + -8) = &UNK_10193ae16;
    FUN_10004bc80(&UNK_101e26078,puVar20,uVar16);
  }
  if (puStack_24d8 != (undefined *)0x0) {
    lStack_24d0 = 0;
    *(undefined **)(puVar22 + -8) = &UNK_10193ae2b;
    func_0x0001003afc60();
    puStack_24d8 = (undefined *)0x0;
    uStack_24c8 = 0;
  }
  if (*(longlong *)(puVar22 + 0x48) != 0) {
    *(undefined8 *)(puVar22 + 0x50) = 0;
    *(undefined **)(puVar22 + -8) = &UNK_10193ae47;
    func_0x0001003afc60();
  }
code_r0x00010193ae53:
  *(undefined **)(puVar22 + -8) = &UNK_10193ae62;
  FUN_1015efaf0(uStack_38 ^ (ulonglong)puVar22);
  return;
}

