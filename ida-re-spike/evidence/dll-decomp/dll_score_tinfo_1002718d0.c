// requested: score_tinfo
// resolved: score_tinfo @ 1002718d0


ulonglong score_tinfo(ulonglong *param_1)

{
  code *pcVar1;
  bool bVar2;
  byte bVar3;
  byte bVar4;
  char cVar5;
  byte bVar6;
  int iVar7;
  uint uVar8;
  longlong lVar9;
  ulonglong uVar10;
  undefined *puVar11;
  undefined *puVar12;
  uint uVar13;
  byte bVar14;
  ulonglong uStackX_10;
  undefined8 uStackX_18;
  undefined *puStack_58;
  longlong lStack_50;
  undefined8 uStack_48;
  
                    /* 0x2718d0  1588  score_tinfo */
  puVar12 = (undefined *)0x0;
  puStack_58 = (undefined *)0x0;
  lStack_50 = 0;
  uStack_48 = 0;
  if ((*param_1 >> 8 & 1) == 0) {
code_r0x000100271942:
    bVar2 = false;
  }
  else {
    lVar9 = get_tinfo_pdata(&puStack_58,*param_1,0);
    puVar12 = puStack_58;
    if (lVar9 == 0) goto code_r0x000100271942;
    puVar11 = &UNK_10198c24b;
    if (lStack_50 != 0) {
      puVar11 = puStack_58;
    }
    iVar7 = func_0x0001015f0e32(puVar11,&UNK_1019b3770);
    if (iVar7 != 0) goto code_r0x000100271942;
    bVar2 = true;
  }
  if (((*param_1 >> 8 & 1) == 0) || (bVar2)) {
    uStackX_10 = 0;
    copy_tinfo_t(&uStackX_10,param_1);
    uVar13 = 0;
    do {
      uVar8 = 0;
      if ((uVar13 != 0) && (uVar8 = uVar13 * 100, uVar8 < uVar13)) {
        uVar13 = 0xffffffff;
        goto code_r0x000100271b50;
      }
      if (bVar2) {
        bVar3 = get_tinfo_property(uStackX_10,2);
      }
      else {
        bVar3 = (byte)uStackX_10;
      }
      bVar4 = bVar3 & 0xf;
      bVar14 = bVar3 >> 4 & 3;
      uVar13 = uVar8;
      switch(bVar4) {
      case 1:
        goto code_r0x000100271ab5;
      case 2:
      case 3:
      case 4:
      case 5:
      case 6:
      case 7:
        bVar6 = getinf_flag(3,4);
        if (bVar4 != (byte)((bVar6 ^ 1) * '\x02' + 5)) {
          if (5 < (byte)(bVar4 - 2)) {
            if (under_debugger == '\0') {
              interr(0x29b);
              pcVar1 = (code *)swi(3);
              uVar10 = (*pcVar1)();
              return uVar10;
            }
            pcVar1 = (code *)swi(3);
            uVar10 = (*pcVar1)();
            return uVar10;
          }
          uVar13 = FUN_10018fec0();
          bVar6 = getinf(0x3b);
          if ((uVar13 != bVar6) || ((bVar14 != 0 && ((bVar3 & 0x30) != 0x10)))) {
            uVar13 = uVar8 + 10 + (uint)bVar14;
            goto code_r0x000100271b50;
          }
        }
        uVar13 = uVar8 + bVar14 + (bVar4 != 7) + 1;
        goto code_r0x000100271b50;
      case 8:
        uVar13 = uVar8 + 0xf + (uint)bVar14;
        goto code_r0x000100271b50;
      case 9:
        uVar13 = uVar8 + 0x14 + (uint)bVar14;
        goto code_r0x000100271b50;
      case 10:
        uStackX_18 = 0;
        uStackX_18 = get_tinfo_property(uStackX_10,9);
        copy_tinfo_t(&uStackX_10,&uStackX_18);
        clear_tinfo_t(&uStackX_18);
        uVar13 = uVar8 + 0x1e;
        bVar2 = false;
        break;
      case 0xb:
        uStackX_18 = 0;
        uStackX_18 = get_tinfo_property(uStackX_10,0xb);
        copy_tinfo_t(&uStackX_10,&uStackX_18);
        clear_tinfo_t(&uStackX_18);
        uVar13 = uVar8 + 0x28;
        bVar2 = false;
        break;
      case 0xc:
        uVar13 = uVar8 + 0x32;
        goto code_r0x000100271b50;
      case 0xd:
        uVar13 = uVar8 + 0x3c;
        if ((((uStackX_10 >> 8 & 1) == 0) || (bVar2)) ||
           (cVar5 = get_tinfo_property(uStackX_10,2), cVar5 == '\0')) goto code_r0x000100271b50;
        if ((bVar3 & 0x3f) == 0x3d) {
          uVar13 = uVar8 + 0x3d;
        }
        bVar2 = true;
        break;
      default:
        goto code_r0x000100271b50;
      }
    } while( true );
  }
  uVar13 = (((byte)*param_1 & 0x3f) == 0x3d) - 2;
code_r0x000100271b5e:
  if (puVar12 != (undefined *)0x0) {
    lStack_50 = 0;
    qfree(puVar12);
  }
  return (ulonglong)uVar13;
code_r0x000100271ab5:
  uVar13 = uVar8 + 5 + (uint)bVar14;
code_r0x000100271b50:
  clear_tinfo_t(&uStackX_10);
  puVar12 = puStack_58;
  goto code_r0x000100271b5e;
}

