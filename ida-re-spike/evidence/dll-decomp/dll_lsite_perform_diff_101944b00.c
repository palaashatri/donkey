// requested: lsite_perform_diff
// resolved: lsite_perform_diff @ 101944b00


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4
lsite_perform_diff(undefined8 param_1,undefined8 param_2,undefined *param_3,undefined8 param_4,
                  undefined8 param_5,undefined *param_6,char param_7,char param_8,char *param_9,
                  longlong *param_10)

{
  ulonglong uVar1;
  undefined *puVar2;
  char cVar3;
  undefined8 uVar4;
  undefined *puVar5;
  undefined4 uVar6;
  longlong lVar7;
  longlong lVar8;
  char *pcVar9;
  longlong lVar10;
  char *pcVar11;
  undefined *puStack_168;
  ulonglong uStack_160;
  ulonglong uStack_158;
  undefined *puStack_150;
  ulonglong uStack_148;
  ulonglong uStack_140;
  undefined1 *puStack_138;
  longlong lStack_130;
  undefined8 uStack_128;
  longlong lStack_120;
  longlong lStack_118;
  undefined8 uStack_110;
  longlong lStack_108;
  longlong lStack_100;
  undefined8 uStack_f8;
  char *pcStack_f0;
  longlong lStack_e8;
  undefined8 uStack_e0;
  char *pcStack_d8;
  longlong lStack_d0;
  undefined8 uStack_c8;
  undefined *puStack_c0;
  ulonglong uStack_b8;
  ulonglong uStack_b0;
  undefined *puStack_a8;
  ulonglong uStack_a0;
  ulonglong uStack_98;
  undefined8 uStack_88;
  undefined4 uStack_80;
  undefined *puStack_78;
  undefined *puStack_70;
  undefined8 uStack_68;
  undefined8 uStack_60;
  undefined8 uStack_58;
  undefined8 uStack_50;
  undefined8 uStack_48;
  undefined8 uStack_40;
  
  if (param_8 == '\0') {
    set_error_string(0,&UNK_101e28eb0);
    uVar6 = 0x21;
  }
  else {
    pcStack_d8 = (char *)0x0;
    lStack_d0 = 0;
    uStack_c8 = 0;
    hvui_get_idaexe_path(&pcStack_d8);
    if (param_10 != (longlong *)0x0) {
      (**(code **)(*param_10 + 0x18))(param_10);
    }
    pcVar11 = "";
    if (lStack_d0 != 0) {
      pcVar11 = pcStack_d8;
    }
    puStack_c0 = (undefined *)0x0;
    uStack_b8 = 0;
    uStack_b0 = 0;
    puStack_150 = (undefined *)0x0;
    uStack_148 = 0;
    uStack_140 = 0;
code_r0x000101940110:
    while( true ) {
      cVar3 = *pcVar11;
      pcVar9 = pcVar11 + 1;
      if (cVar3 != '%') break;
      cVar3 = *pcVar9;
      pcVar9 = pcVar11 + 2;
      pcVar11 = pcVar9;
      switch(cVar3) {
      case '<':
        FUN_101940b50(&puStack_150);
        break;
      default:
        goto code_r0x00010194045b;
      case '>':
        FUN_101940b50(&puStack_150);
        break;
      case 'I':
        lStack_120 = 0;
        lStack_118 = 0;
        uStack_110 = 0;
        get_install_root(&lStack_120);
        lVar10 = lStack_118 + -1;
        if (lStack_118 == 0) {
          lVar10 = 0;
        }
        if (lVar10 != 0) {
          lVar7 = uStack_148 - 1;
          if (uStack_148 == 0) {
            lVar7 = 0;
          }
          uVar1 = lVar10 + lVar7 + 1;
          if (uStack_140 < uVar1) {
            puStack_150 = (undefined *)qvector_reserve(&puStack_150,puStack_150,uVar1,1);
          }
          puStack_150[lVar10 + lVar7] = 0;
          uStack_148 = uVar1;
          func_0x0001015f0de4(puStack_150 + lVar7,lStack_120,lVar10);
        }
        if (lStack_120 != 0) {
          lStack_118 = 0;
          func_0x0001003afc60();
        }
        break;
      case '[':
        FUN_101940b50(&puStack_150);
        break;
      case ']':
        FUN_101940b50(&puStack_150);
        break;
      case 'b':
        lStack_108 = 0;
        lStack_100 = 0;
        uStack_f8 = 0;
        quote_cmdline_arg(&lStack_108);
        lVar10 = lStack_100 + -1;
        if (lStack_100 == 0) {
          lVar10 = 0;
        }
        if (lVar10 != 0) {
          lVar7 = uStack_148 - 1;
          if (uStack_148 == 0) {
            lVar7 = 0;
          }
          uVar1 = lVar7 + lVar10 + 1;
          if (uStack_140 < uVar1) {
            puStack_150 = (undefined *)qvector_reserve(&puStack_150,puStack_150,uVar1,1);
          }
          puStack_150[lVar7 + lVar10] = 0;
          uStack_148 = uVar1;
          func_0x0001015f0de4(puStack_150 + lVar7,lStack_108,lVar10);
        }
        if (lStack_108 != 0) {
          lStack_100 = 0;
          func_0x0001003afc60();
        }
        break;
      case 'i':
        puStack_138 = (undefined1 *)0x0;
        lStack_130 = 0;
        uStack_128 = 0;
        puStack_138 = (undefined1 *)qvector_reserve(&puStack_138,0,1);
        lStack_130 = 1;
        *puStack_138 = 0;
        quote_cmdline_arg(&puStack_138);
        lVar10 = lStack_130 + -1;
        if (lStack_130 == 0) {
          lVar10 = 0;
        }
        if (lVar10 != 0) {
          if (uStack_148 == 0) {
            lVar7 = 0;
          }
          else {
            lVar7 = uStack_148 - 1;
          }
          uVar1 = lVar7 + lVar10 + 1;
          if (uStack_140 < uVar1) {
            puStack_150 = (undefined *)qvector_reserve(&puStack_150,puStack_150,uVar1,1);
          }
          puStack_150[lVar7 + lVar10] = 0;
          uStack_148 = uVar1;
          func_0x0001015f0de4(puStack_150 + lVar7,puStack_138,lVar10);
        }
        if (puStack_138 != (undefined1 *)0x0) {
          lStack_130 = 0;
          func_0x0001003afc60();
        }
        break;
      case 'l':
        FUN_101940b50(&puStack_150);
        break;
      case 'r':
        FUN_101940b50(&puStack_150);
      }
    }
code_r0x00010194045b:
    if (cVar3 != '\0') {
      lVar10 = uStack_148 - 1;
      if (uStack_148 == 0) {
        lVar10 = 0;
      }
      uVar1 = lVar10 + 2;
      if (uStack_140 < uVar1) {
        puStack_150 = (undefined *)qvector_reserve(&puStack_150,puStack_150,uVar1,1);
      }
      puStack_150[lVar10] = cVar3;
      puStack_150[lVar10 + 1] = 0;
      pcVar11 = pcVar9;
      uStack_148 = uVar1;
      goto code_r0x000101940110;
    }
    puStack_c0 = puStack_150;
    uStack_b8 = uStack_148;
    uStack_b0 = uStack_140;
    pcStack_f0 = (char *)0x0;
    lStack_e8 = 0;
    uStack_e0 = 0;
    cVar3 = qgetenv(&UNK_101e28ea0,&pcStack_f0);
    if ((cVar3 != '\0') && (param_9 = "", lStack_e8 != 0)) {
      param_9 = pcStack_f0;
    }
    puStack_a8 = (undefined *)0x0;
    uStack_a0 = 0;
    uStack_98 = 0;
    puStack_168 = (undefined *)0x0;
    uStack_160 = 0;
    uStack_158 = 0;
code_r0x000101940570:
    while( true ) {
      puVar2 = puStack_150;
      uVar1 = uStack_160;
      puVar5 = puStack_168;
      lVar10 = 0;
      cVar3 = *param_9;
      pcVar11 = param_9 + 1;
      if (cVar3 != '%') break;
      cVar3 = *pcVar11;
      pcVar11 = param_9 + 2;
      param_9 = pcVar11;
      switch(cVar3) {
      case '<':
        FUN_101940b50(&puStack_168);
        break;
      default:
        goto code_r0x0001019408d3;
      case '>':
        puVar5 = &UNK_1019aa2f8;
        if (param_7 == '\0') {
          puVar5 = &UNK_101993c50;
        }
        FUN_101940b50(&puStack_168,puVar5);
        break;
      case 'I':
        lStack_108 = 0;
        lStack_100 = 0;
        uStack_f8 = 0;
        get_install_root(&lStack_108);
        lVar7 = lStack_100 + -1;
        if (lStack_100 == 0) {
          lVar7 = lVar10;
        }
        if (lVar7 != 0) {
          lVar10 = uStack_160 - 1;
          if (uStack_160 == 0) {
            lVar10 = 0;
          }
          uVar1 = lVar7 + lVar10 + 1;
          if (uStack_158 < uVar1) {
            puStack_168 = (undefined *)qvector_reserve(&puStack_168,puStack_168,uVar1,1);
          }
          puStack_168[lVar7 + lVar10] = 0;
          uStack_160 = uVar1;
          func_0x0001015f0de4(puStack_168 + lVar10,lStack_108,lVar7);
        }
        if (lStack_108 != 0) {
          lStack_100 = 0;
          func_0x0001003afc60();
          lStack_108 = 0;
          uStack_f8 = 0;
        }
        break;
      case '[':
        puVar5 = param_3;
        if (param_3 == (undefined *)0x0) {
          puVar5 = &UNK_10198f3cf;
        }
        FUN_101940b50(&puStack_168,puVar5);
        break;
      case ']':
        puVar5 = param_6;
        if (param_6 == (undefined *)0x0) {
          puVar5 = &UNK_10198f3cf;
        }
        FUN_101940b50(&puStack_168,puVar5);
        break;
      case 'b':
        lStack_120 = 0;
        lStack_118 = 0;
        uStack_110 = 0;
        quote_cmdline_arg(&lStack_120);
        lVar7 = lStack_118 + -1;
        if (lStack_118 == 0) {
          lVar7 = lVar10;
        }
        if (lVar7 != 0) {
          lVar10 = uStack_160 - 1;
          if (uStack_160 == 0) {
            lVar10 = 0;
          }
          uVar1 = lVar7 + lVar10 + 1;
          if (uStack_158 < uVar1) {
            puStack_168 = (undefined *)qvector_reserve(&puStack_168,puStack_168,uVar1,1);
          }
          puStack_168[lVar7 + lVar10] = 0;
          uStack_160 = uVar1;
          func_0x0001015f0de4(puStack_168 + lVar10,lStack_120,lVar7);
        }
        if (lStack_120 != 0) {
          lStack_118 = 0;
          func_0x0001003afc60();
          lStack_120 = 0;
          uStack_110 = 0;
        }
        break;
      case 'i':
        puStack_138 = (undefined1 *)0x0;
        lStack_130 = 0;
        uStack_128 = 0;
        puStack_138 = (undefined1 *)qvector_reserve(&puStack_138,0,1);
        lStack_130 = 1;
        *puStack_138 = 0;
        quote_cmdline_arg(&puStack_138);
        lVar7 = lStack_130 + -1;
        if (lStack_130 == 0) {
          lVar7 = lVar10;
        }
        if (lVar7 != 0) {
          lVar8 = uStack_160 - 1;
          if (uStack_160 == 0) {
            lVar8 = lVar10;
          }
          uVar1 = lVar8 + lVar7 + 1;
          if (uStack_158 < uVar1) {
            puStack_168 = (undefined *)qvector_reserve(&puStack_168,puStack_168,uVar1,1);
          }
          puStack_168[lVar8 + lVar7] = 0;
          uStack_160 = uVar1;
          func_0x0001015f0de4(puStack_168 + lVar8,puStack_138,lVar7);
        }
        if (puStack_138 != (undefined1 *)0x0) {
          lStack_130 = 0;
          func_0x0001003afc60();
          puStack_138 = (undefined1 *)0x0;
          uStack_128 = 0;
        }
        break;
      case 'l':
        FUN_101940b50(&puStack_168,param_2);
        break;
      case 'r':
        FUN_101940b50(&puStack_168,param_5);
      }
    }
code_r0x0001019408d3:
    if (cVar3 != '\0') {
      lVar10 = uStack_160 - 1;
      if (uStack_160 == 0) {
        lVar10 = 0;
      }
      uVar1 = lVar10 + 2;
      if (uStack_158 < uVar1) {
        puStack_168 = (undefined *)qvector_reserve(&puStack_168,puStack_168,uVar1,1);
      }
      puStack_168[lVar10] = cVar3;
      puStack_168[lVar10 + 1] = 0;
      param_9 = pcVar11;
      uStack_160 = uVar1;
      goto code_r0x000101940570;
    }
    puStack_a8 = puStack_168;
    uStack_a0 = uStack_160;
    uStack_98 = uStack_158;
    puStack_168 = (undefined *)0x0;
    uStack_160 = 0;
    uStack_158 = 0;
    uStack_88 = 0x50;
    uStack_80 = 0;
    uStack_68 = _UNK_10198f990;
    uStack_60 = _UNK_10198f998;
    uStack_58 = _UNK_1019a14c0;
    uStack_50 = _UNK_1019a14c8;
    uStack_48 = 0;
    uStack_40 = 0;
    puStack_78 = &UNK_10198c24b;
    if (uStack_148 != 0) {
      puStack_78 = puStack_150;
    }
    puStack_70 = &UNK_10198c24b;
    if (uVar1 != 0) {
      puStack_70 = puVar5;
    }
    lVar10 = (*pcRam0000000101fd15e0)(&uStack_88,0);
    if (lVar10 == 0) {
      uVar4 = get_errdesc(puStack_78,0xffffffff);
      set_error_string(0,uVar4);
    }
    if (puVar5 != (undefined *)0x0) {
      func_0x0001003afc60(puVar5);
    }
    if (pcStack_f0 != (char *)0x0) {
      lStack_e8 = 0;
      func_0x0001003afc60();
      pcStack_f0 = (char *)0x0;
      uStack_e0 = 0;
    }
    if (puVar2 != (undefined *)0x0) {
      func_0x0001003afc60(puVar2);
    }
    if (param_10 == (longlong *)0x0) {
      uVar6 = 0;
      if (lVar10 == 0) {
        uVar6 = 0x21;
      }
    }
    else {
      cVar3 = (**(code **)(*param_10 + 8))(param_10,lVar10);
      uVar6 = 0x21;
      if (cVar3 != '\0') {
        uVar6 = 0;
      }
    }
    if (pcStack_d8 != (char *)0x0) {
      lStack_d0 = 0;
      func_0x0001003afc60();
    }
  }
  return uVar6;
}

