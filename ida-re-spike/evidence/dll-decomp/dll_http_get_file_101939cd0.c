// requested: http_get_file
// resolved: http_get_file @ 101939cd0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void http_get_file(longlong param_1,undefined8 *param_2,undefined8 *param_3)

{
  undefined8 *puVar1;
  char *pcVar2;
  code *pcVar3;
  bool bVar4;
  char cVar5;
  int iVar6;
  longlong lVar7;
  longlong lVar8;
  longlong lVar9;
  longlong *plVar10;
  ulonglong uVar11;
  uint uVar12;
  undefined *puVar13;
  undefined1 *puVar14;
  undefined *puVar15;
  uint uVar16;
  undefined8 uStackX_18;
  longlong alStack_4468 [4];
  undefined1 auStack_4448 [1024];
  undefined1 auStack_4048 [16384];
  ulonglong uStack_48;
  undefined8 uStack_40;
  
                    /* 0x1939cd0  896  http_get_file */
  uStack_40 = &UNK_101939cf2;
  lVar7 = FUN_1015f0350();
  lVar7 = -lVar7;
  uStack_48 = _DAT_101fb7140 ^ (ulonglong)(auStack_4048 + lVar7 + 0x4010);
  puVar14 = auStack_4048 + lVar7 + 0x4010;
  if ((*(char **)(param_1 + 0x10) == (char *)0x0) ||
     (puVar14 = auStack_4048 + lVar7 + 0x4010, **(char **)(param_1 + 0x10) == '\0'))
  goto code_r0x00010193a201;
  pcVar2 = *(char **)(param_1 + 0x18);
  puVar14 = auStack_4048 + lVar7 + 0x4010;
  if ((pcVar2 == (char *)0x0) || (puVar14 = auStack_4048 + lVar7 + 0x4010, *pcVar2 != '/'))
  goto code_r0x00010193a201;
  *(undefined8 *)((longlong)alStack_4468 + lVar7 + 0x4488) = 0;
  *(undefined8 *)((longlong)alStack_4468 + lVar7 + 0x4490) = 0;
  *(undefined8 *)((longlong)alStack_4468 + lVar7 + 0x4498) = 0;
  puVar15 = &UNK_101e26348;
  if ((*(byte *)(param_1 + 8) & 0x10) != 0) {
    puVar15 = &UNK_101e26340;
  }
  *(char **)(auStack_4048 + lVar7 + 0x4030) = pcVar2;
  *(undefined **)((longlong)&uStack_40 + lVar7) = &UNK_101939d7a;
  FUN_10002cc20((longlong)alStack_4468 + lVar7 + 0x4488,&UNK_101e26350,puVar15);
  *(undefined8 *)((longlong)alStack_4468 + lVar7 + 0x4480) = 0;
  lVar8 = 0;
  auStack_4048[lVar7 + 0x4040] = 0;
  *(undefined **)((longlong)&uStack_40 + lVar7) = &UNK_101939d8f;
  iVar6 = InternetAttemptConnect(0);
  puVar14 = auStack_4048 + lVar7 + 0x4010;
  if (iVar6 == 0) {
    if ((*_UNK_101e2c118 & 0x100000) != 0) {
      puVar15 = &UNK_10198c24b;
      if (*(longlong *)((longlong)alStack_4468 + lVar7 + 0x4490) != 0) {
        puVar15 = *(undefined **)((longlong)alStack_4468 + lVar7 + 0x4488);
      }
      *(undefined **)((longlong)&uStack_40 + lVar7) = &UNK_101939e0b;
      FUN_10004bc80(&UNK_101e26060,&UNK_101e2611c,&UNK_101e26360);
      *(undefined **)((longlong)&uStack_40 + lVar7) = &UNK_101939e1a;
      FUN_10004bc80(&UNK_10198f5c8,puVar15);
      puVar14 = auStack_4048 + lVar7 + 0x4010;
    }
    *(undefined8 *)(puVar14 + 0x70) = 0;
    *(undefined8 *)(puVar14 + 0x78) = 0;
    lVar7 = 0;
    bVar4 = false;
    pcVar3 = (code *)*_UNK_101e2c110;
    *(undefined **)(puVar14 + -8) = &UNK_101939e3e;
    cVar5 = (*pcVar3)(0x1b);
    if (cVar5 == '\0') {
      *(undefined4 *)(puVar14 + 0x20) = 0;
      *(undefined **)(puVar14 + -8) = &UNK_101939e62;
      lVar9 = InternetOpenA(&UNK_101e26360,0,0,0);
      *(longlong *)(puVar14 + 0x50) = lVar9;
      if (lVar9 != 0) {
        pcVar3 = (code *)*_UNK_101e2c110;
        *(undefined **)(puVar14 + -8) = &UNK_101939e81;
        cVar5 = (*pcVar3)(0x1b);
        if (cVar5 != '\0') goto code_r0x00010193a0ef;
        uVar12 = ~(*(int *)(param_1 + 8) << 0xf) & 0x200000;
        uVar16 = uVar12 | 0x848cc200;
        if ((*(byte *)(param_1 + 8) & 0x10) != 0) {
          uVar16 = uVar12 | 0x840cc200;
        }
        plVar10 = *(longlong **)(param_1 + 0x20);
        if (plVar10 == (longlong *)0x0) {
          lVar8 = *(longlong *)(puVar14 + 0x78);
          lVar9 = *(longlong *)(puVar14 + 0x70);
        }
        else {
          lVar9 = 0;
          *(undefined8 *)(puVar14 + 0x38) = 0;
          lVar8 = 0;
          *(undefined8 *)(puVar14 + 0x40) = 0;
          uVar11 = 0;
          *(undefined8 *)(puVar14 + 0x48) = 0;
          if (*plVar10 != 0) {
            while( true ) {
              if (uVar11 < lVar8 + 1U) {
                *(undefined **)(puVar14 + -8) = &UNK_101939efc;
                lVar9 = qvector_reserve(puVar14 + 0x38,lVar9,lVar8 + 1U,0x18);
                *(longlong *)(puVar14 + 0x38) = lVar9;
                lVar8 = *(longlong *)(puVar14 + 0x40);
              }
              puVar1 = (undefined8 *)(lVar9 + lVar8 * 0x18);
              *puVar1 = 0;
              puVar1[1] = 0;
              puVar1[2] = 0;
              *(longlong *)(puVar14 + 0x40) = *(longlong *)(puVar14 + 0x40) + 1;
              lVar8 = plVar10[1];
              lVar9 = *plVar10;
              *(undefined **)(puVar14 + -8) = &UNK_101939f34;
              FUN_10002cc20(puVar1,&UNK_101990938,lVar9,lVar8);
              plVar10 = plVar10 + 2;
              if (*plVar10 == 0) break;
              uVar11 = *(ulonglong *)(puVar14 + 0x48);
              lVar8 = *(longlong *)(puVar14 + 0x40);
              lVar9 = *(longlong *)(puVar14 + 0x38);
            }
          }
          *(undefined **)(puVar14 + -8) = &UNK_101939f64;
          plVar10 = (longlong *)FUN_100071670(alStack_4468,puVar14 + 0x38,&UNK_101991958);
          lVar9 = *plVar10;
          *plVar10 = 0;
          lVar8 = plVar10[1];
          plVar10[1] = 0;
          plVar10[2] = 0;
          *(longlong *)(puVar14 + 0x70) = lVar9;
          *(longlong *)(puVar14 + 0x78) = lVar8;
          if (alStack_4468[0] != 0) {
            alStack_4468[1] = 0;
            *(undefined **)(puVar14 + -8) = &UNK_101939f9d;
            func_0x0001003afc60();
          }
          *(undefined **)(puVar14 + -8) = &UNK_101939fa8;
          FUN_10002e400(puVar14 + 0x38);
        }
        if (lVar8 == 0) {
          lVar8 = 0;
        }
        else {
          lVar8 = lVar8 + -1;
        }
        puVar15 = &UNK_10198c24b;
        if (*(longlong *)(puVar14 + 0x60) != 0) {
          puVar15 = *(undefined **)(puVar14 + 0x58);
        }
        *(undefined8 *)(puVar14 + 0x28) = 0;
        *(uint *)(puVar14 + 0x20) = uVar16;
        *(undefined **)(puVar14 + -8) = &UNK_101939ff1;
        lVar8 = InternetOpenUrlA(*(undefined8 *)(puVar14 + 0x50),puVar15,lVar9,lVar8);
        cVar5 = '\0';
        if (lVar8 != 0) {
          pcVar3 = (code *)*_UNK_101e2c110;
          *(undefined **)(puVar14 + -8) = &UNK_10193a012;
          cVar5 = (*pcVar3)(0x1b);
          if (cVar5 == '\0') {
            puVar14[0x30] = 1;
            *(undefined **)(puVar14 + -8) = &UNK_10193a031;
            FUN_100056c60(&UNK_101e26370);
            *(undefined **)(puVar14 + -8) = &UNK_10193a04c;
            iVar6 = InternetReadFile(lVar8,auStack_4048,0x4000,puVar14 + 0x34);
            if (iVar6 != 0) {
              do {
                uVar16 = *(uint *)(puVar14 + 0x34);
                if (uVar16 == 0) {
                  bVar4 = true;
                  break;
                }
                puVar1 = (undefined8 *)*param_2;
                *(undefined8 **)(puVar14 + 0x20) = param_3;
                pcVar3 = (code *)*puVar1;
                *(undefined **)(puVar14 + -8) = &UNK_10193a080;
                uVar11 = (*pcVar3)(param_2,auStack_4048,1,uVar16);
                if (uVar11 != uVar16) goto code_r0x00010193a151;
                lVar7 = lVar7 + (ulonglong)*(uint *)(puVar14 + 0x34);
                *(undefined **)(puVar14 + -8) = &UNK_10193a09f;
                FUN_100076b50(&UNK_101e26388,lVar7);
                pcVar3 = (code *)*_UNK_101e2c110;
                *(undefined **)(puVar14 + -8) = &UNK_10193a0b0;
                cVar5 = (*pcVar3)(0x1b);
                if (cVar5 != '\0') break;
                *(undefined **)(puVar14 + -8) = &UNK_10193a0d5;
                iVar6 = InternetReadFile(lVar8,auStack_4048,0x4000,puVar14 + 0x34);
              } while (iVar6 != 0);
            }
          }
        }
        goto code_r0x00010193a0f4;
      }
      lVar9 = *(longlong *)(puVar14 + 0x70);
code_r0x00010193a119:
      *(undefined **)(puVar14 + -8) = &UNK_10193a127;
      FUN_101939580(auStack_4448,0x400);
      *(undefined **)(puVar14 + -8) = &UNK_10193a130;
      lVar7 = func_0x0001015f0e20(auStack_4448);
      if (lVar7 == 0) {
        param_3[1] = 0;
      }
      else {
        *(undefined **)(puVar14 + -8) = &UNK_10193a144;
        FUN_10002b4d0(param_3,auStack_4448,lVar7);
      }
    }
    else {
code_r0x00010193a0ef:
      lVar9 = *(longlong *)(puVar14 + 0x70);
code_r0x00010193a0f4:
      if (cVar5 == '\0') {
        if (!bVar4) goto code_r0x00010193a119;
      }
      else {
        *(undefined **)(puVar14 + -8) = &UNK_10193a10d;
        FUN_10002b4d0(param_3,&UNK_101e26328,0x15);
        bVar4 = false;
      }
    }
    if (puVar14[0x30] != '\0') {
code_r0x00010193a151:
      pcVar3 = (code *)*_UNK_101e2c110;
      *(undefined **)(puVar14 + -8) = &UNK_10193a16a;
      (*pcVar3)(0x18,10,0);
    }
    if (lVar8 != 0) {
      *(undefined **)(puVar14 + -8) = &UNK_10193a178;
      InternetCloseHandle(lVar8);
    }
    if (*(longlong *)(puVar14 + 0x50) != 0) {
      *(undefined **)(puVar14 + -8) = &UNK_10193a18b;
      InternetCloseHandle(*(longlong *)(puVar14 + 0x50));
    }
    if ((*_UNK_101e2c118 & 0x100000) != 0) {
      puVar15 = &UNK_10198c24b;
      if (param_3[1] != 0) {
        puVar15 = (undefined *)*param_3;
      }
      puVar13 = &UNK_10199f4b4;
      if (bVar4) {
        puVar13 = &UNK_101d67584;
      }
      *(undefined **)(puVar14 + -8) = &UNK_10193a1cf;
      FUN_10004bc80(&UNK_101e26078,puVar13,puVar15);
    }
    if (lVar9 != 0) {
      *(undefined **)(puVar14 + -8) = &UNK_10193a1e0;
      func_0x0001003afc60(lVar9);
    }
  }
  else {
    *(undefined **)((longlong)&uStack_40 + lVar7) = &UNK_101939da1;
    FUN_101939580(auStack_4448,0x400);
    *(undefined **)((longlong)&uStack_40 + lVar7) = &UNK_101939daa;
    lVar8 = func_0x0001015f0e20(auStack_4448);
    puVar14 = auStack_4048 + lVar7 + 0x4010;
    if (lVar8 == 0) {
      param_3[1] = 0;
    }
    else {
      *(undefined **)((longlong)&uStack_40 + lVar7) = &UNK_101939dbe;
      FUN_10002b4d0(param_3,auStack_4448,lVar8);
      puVar14 = auStack_4048 + lVar7 + 0x4010;
    }
  }
  if (*(longlong *)(puVar14 + 0x58) != 0) {
    *(undefined8 *)(puVar14 + 0x60) = 0;
    *(undefined **)(puVar14 + -8) = &UNK_10193a1f7;
    func_0x0001003afc60();
  }
code_r0x00010193a201:
  *(undefined **)(puVar14 + -8) = &UNK_10193a210;
  FUN_1015efaf0(uStack_48 ^ (ulonglong)puVar14);
  return;
}

