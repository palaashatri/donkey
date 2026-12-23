// requested: value_repr_t__print_
// resolved: value_repr_t__print_ @ 1001888c0


longlong value_repr_t__print_(ulonglong *param_1,longlong *param_2,char param_3)

{
  ulonglong uVar1;
  char *pcVar2;
  code *pcVar3;
  char cVar4;
  longlong lVar5;
  undefined8 *puVar6;
  longlong lVar7;
  ulonglong *puVar8;
  uint uVar9;
  undefined *puVar10;
  ulonglong uVar11;
  longlong lStack_88;
  ulonglong uStack_80;
  ulonglong uStack_78;
  undefined *puStack_70;
  longlong lStack_68;
  ulonglong uStack_60;
  longlong alStack_58 [4];
  
                    /* 0x1888c0  1854  value_repr_t__print_ */
  lStack_88 = 0;
  uStack_80 = 0;
  uStack_78 = 0;
  uVar11 = *param_1;
  uVar9 = (uint)uVar11 & 0xf;
  switch(uVar9) {
  case 0:
    if ((uVar11 >> 10 & 1) != 0) {
      FUN_10002b4d0(&lStack_88,&UNK_10199ee90,8);
    }
    break;
  case 1:
    puVar10 = &UNK_10199ef38;
    if ((uVar11 >> 10 & 1) != 0) {
      puVar10 = &UNK_10199ef28;
    }
    lVar7 = func_0x0001015f0e20(puVar10);
    if (lVar7 == 0) {
code_r0x000100188ae2:
      uStack_80 = 0;
    }
    else {
      uVar11 = lVar7 + 1;
      lVar5 = 0;
      if (uVar11 != 0) {
        lVar5 = qvector_reserve(&lStack_88,0,uVar11,1);
        lStack_88 = lVar5;
      }
      uStack_80 = uVar11;
      func_0x0001015f0dc6(lVar5,puVar10,lVar7);
      *(undefined1 *)(lStack_88 + lVar7) = 0;
    }
    break;
  case 2:
    puVar10 = &UNK_10199ef58;
    if ((uVar11 >> 10 & 1) != 0) {
      puVar10 = &UNK_10199ef48;
    }
    lVar7 = func_0x0001015f0e20(puVar10);
    if (lVar7 == 0) goto code_r0x000100188ae2;
    FUN_10002ca00(&lStack_88,lVar7 + 1);
    func_0x0001015f0dc6(lStack_88,puVar10,lVar7);
    *(undefined1 *)(lStack_88 + lVar7) = 0;
    break;
  case 3:
    puVar10 = &UNK_10199ef78;
    if ((uVar11 >> 10 & 1) != 0) {
      puVar10 = &UNK_10199ef68;
    }
    lVar7 = func_0x0001015f0e20(puVar10);
    if (lVar7 == 0) goto code_r0x000100188ae2;
    uVar11 = lVar7 + 1;
    lVar5 = 0;
    if (uVar11 != 0) {
      lVar5 = qvector_reserve(&lStack_88,0,uVar11,1);
      lStack_88 = lVar5;
    }
    uStack_80 = uVar11;
    func_0x0001015f0dc6(lVar5,puVar10,lVar7);
    *(undefined1 *)(lStack_88 + lVar7) = 0;
    break;
  case 4:
    puVar10 = &UNK_10199ef98;
    if ((uVar11 >> 10 & 1) != 0) {
      puVar10 = &UNK_10199ef88;
    }
    lVar7 = func_0x0001015f0e20(puVar10);
    if (lVar7 == 0) goto code_r0x000100188ae2;
    uVar11 = lVar7 + 1;
    lVar5 = 0;
    if (uVar11 != 0) {
      lVar5 = qvector_reserve(&lStack_88,0,uVar11,1);
      lStack_88 = lVar5;
    }
    uStack_80 = uVar11;
    func_0x0001015f0dc6(lVar5,puVar10,lVar7);
    *(undefined1 *)(lStack_88 + lVar7) = 0;
    break;
  case 5:
    FUN_10002ca00(&lStack_88,0xc);
    func_0x0001015f0dc6(lStack_88,&UNK_10199efb8,0xb);
    *(undefined1 *)(lStack_88 + 0xb) = 0;
    break;
  case 6:
    lStack_88 = qvector_reserve(&lStack_88,0,0xb,1);
    uStack_80 = 0xb;
    func_0x0001015f0dc6(lStack_88,&UNK_10199efa8,10);
    *(undefined1 *)(lStack_88 + 10) = 0;
    break;
  case 7:
    FUN_10002ca00(&lStack_88,0xb);
    func_0x0001015f0dc6(lStack_88,&UNK_10199efc8,10);
    *(undefined1 *)(lStack_88 + 10) = 0;
    break;
  case 8:
  case 0xb:
    puVar10 = &UNK_10199da50;
    if (uVar9 == 8) {
      puVar10 = &UNK_101999968;
    }
    lVar7 = get_numbered_type_name(0,(uint)param_1[2]);
    if (lVar7 == 0) {
      FUN_10002cc20(&lStack_88,&UNK_10199f038,puVar10,(uint)param_1[2]);
    }
    else {
      FUN_10002cc20(&lStack_88,&UNK_10199f020,puVar10,lVar7);
    }
    if (((*param_1 & 0xf) == 0xb) && (param_1[1] != 0)) {
      FUN_10002b590(&lStack_88,&UNK_10199f050);
    }
    lVar7 = uStack_80 - 1;
    if (uStack_80 == 0) {
      lVar7 = 0;
    }
    uVar11 = lVar7 + 6;
    if (uStack_78 < uVar11) {
      lStack_88 = qvector_reserve(&lStack_88,lStack_88,uVar11,1);
    }
    *(undefined1 *)(lVar7 + 5 + lStack_88) = 0;
    uStack_80 = uVar11;
    func_0x0001015f0dc6(lStack_88 + lVar7,&UNK_10199f05c,5);
    break;
  case 9:
    FUN_100187a90(&lStack_88,param_1 + 1);
    break;
  case 10:
    puStack_70 = (undefined *)0x0;
    lStack_68 = 0;
    uStack_60 = 0;
    cVar4 = print_strlit_type(&puStack_70,(uint)param_1[1],0,0x10);
    if (cVar4 == '\0') {
      FUN_10002cc20(&lStack_88,&UNK_10199eff8,(uint)param_1[1]);
    }
    else {
      puVar10 = &UNK_10198c24b;
      if (lStack_68 != 0) {
        puVar10 = puStack_70;
      }
      FUN_10002cc20(&lStack_88,&UNK_10199efd8,puVar10);
    }
    goto code_r0x000100188d78;
  case 0xc:
    puStack_70 = (undefined *)0x0;
    lStack_68 = 0;
    uStack_60 = 0;
    lVar7 = get_custom_data_type((int)(short)param_1[1]);
    if (lVar7 == 0) {
      FUN_10002cc20(&lStack_88,&UNK_10199f080,(int)(short)param_1[1]);
    }
    else {
      FUN_1001879b0(&puStack_70,*(undefined8 *)(lVar7 + 0x18));
      puVar10 = &UNK_10198c24b;
      if (lStack_68 != 0) {
        puVar10 = puStack_70;
      }
      FUN_10002cc20(&lStack_88,&UNK_10199f068,puVar10);
    }
    lVar7 = get_custom_data_format((int)*(short *)((longlong)param_1 + 10));
    if (lVar7 == 0) {
      FUN_10002b590(&lStack_88,&UNK_10199f0b0,(int)*(short *)((longlong)param_1 + 10));
    }
    else {
      FUN_1001879b0(&puStack_70,*(undefined8 *)(lVar7 + 0x18));
      puVar10 = &UNK_10198c24b;
      if (lStack_68 != 0) {
        puVar10 = puStack_70;
      }
      FUN_10002b590(&lStack_88,&UNK_10199f098,puVar10);
    }
code_r0x000100188d78:
    if (puStack_70 != (undefined *)0x0) {
      lStack_68 = 0;
      qfree();
    }
    break;
  default:
    if (under_debugger == '\0') {
      interr(0xb6c);
      pcVar3 = (code *)swi(3);
      lVar7 = (*pcVar3)();
      return lVar7;
    }
    pcVar3 = (code *)swi(3);
    lVar7 = (*pcVar3)();
    return lVar7;
  }
  puVar8 = (ulonglong *)&UNK_10199eef8;
  do {
    if ((*param_1 & *puVar8) != 0) {
      if (1 < uStack_80) {
        lVar7 = uStack_80 - 1;
        if (uStack_80 == 0) {
          lVar7 = 0;
        }
        uVar11 = lVar7 + 2;
        if (uStack_78 < uVar11) {
          lStack_88 = qvector_reserve(&lStack_88,lStack_88,uVar11,1);
        }
        *(undefined1 *)(lVar7 + lStack_88) = 0x20;
        *(undefined1 *)(lVar7 + 1 + lStack_88) = 0;
        uStack_80 = uVar11;
      }
      pcVar2 = (char *)puVar8[1];
      if (*pcVar2 != '\0') {
        lVar7 = uStack_80 - 1;
        if (uStack_80 == 0) {
          lVar7 = 0;
        }
        uVar11 = lVar7 + 2;
        if (uStack_78 < uVar11) {
          lStack_88 = qvector_reserve(&lStack_88,lStack_88,uVar11,1);
        }
        *(undefined1 *)(lStack_88 + lVar7) = 1;
        *(undefined1 *)(lStack_88 + 1 + lVar7) = 0;
        lVar7 = lVar7 + 1;
        if (uVar11 == 0) {
          lVar7 = 0;
        }
        uVar1 = lVar7 + 2;
        if (uStack_78 < uVar1) {
          uStack_80 = uVar11;
          lStack_88 = qvector_reserve(&lStack_88,lStack_88,uVar1,1);
        }
        *(undefined1 *)(lStack_88 + lVar7) = 0x20;
        *(undefined1 *)(lStack_88 + 1 + lVar7) = 0;
        uStack_80 = uVar1;
        lVar5 = func_0x0001015f0e20(pcVar2);
        lVar7 = uStack_80 - 1;
        if (uStack_80 == 0) {
          lVar7 = 0;
        }
        uVar11 = lVar7 + 1 + lVar5;
        if (uStack_78 < uVar11) {
          lStack_88 = qvector_reserve(&lStack_88,lStack_88,uVar11,1);
        }
        *(undefined1 *)(lStack_88 + lVar7 + lVar5) = 0;
        uStack_80 = uVar11;
        func_0x0001015f0dc6(lStack_88 + lVar7,pcVar2,lVar5);
        lVar7 = uStack_80 - 1;
        if (uStack_80 == 0) {
          lVar7 = 0;
        }
        uVar11 = lVar7 + 2;
        if (uStack_78 < uVar11) {
          lStack_88 = qvector_reserve(&lStack_88,lStack_88,uVar11,1);
        }
        *(undefined1 *)(lStack_88 + lVar7) = 2;
        *(undefined1 *)(lStack_88 + 1 + lVar7) = 0;
        lVar7 = lVar7 + 1;
        if (uVar11 == 0) {
          lVar7 = 0;
        }
        uVar1 = lVar7 + 2;
        if (uStack_78 < uVar1) {
          uStack_80 = uVar11;
          lStack_88 = qvector_reserve(&lStack_88,lStack_88,uVar1,1);
        }
        *(undefined1 *)(lVar7 + lStack_88) = 0x20;
        *(undefined1 *)(lVar7 + 1 + lStack_88) = 0;
        uStack_80 = uVar1;
      }
    }
    puVar8 = puVar8 + 2;
  } while (puVar8 != (ulonglong *)&UNK_10199ef28);
  if ((((uint)*param_1 >> 0xc & 1) == 0) ||
     ((((uint)param_1[5] == 1 && (*(uint *)((longlong)param_1 + 0x2c) == 0)) &&
      ((uint)param_1[6] == 0xffffffff)))) goto code_r0x00010018948a;
  puStack_70 = (undefined *)0x0;
  lStack_68 = 0;
  uStack_60 = 0;
  if (((uint)param_1[5] & 1) == 0) {
    puStack_70 = (undefined *)qvector_reserve(&puStack_70,0,1,0x18);
    lVar7 = lStack_68 * 3;
    puVar6 = (undefined8 *)(puStack_70 + lStack_68 * 0x18);
    *puVar6 = 0;
    puVar6[1] = 0;
    puVar6[2] = 0;
    lStack_68 = lStack_68 + 1;
    FUN_10002e830(puVar6,CONCAT71((int7)((ulonglong)lVar7 >> 8),1));
    FUN_10002e830(puVar6,0x20);
    FUN_10002b430(puVar6,&UNK_10199f0c4,6);
    FUN_10002e830(puVar6,2);
    FUN_10002e830(puVar6,0x20);
  }
  if (((uint)param_1[5] & 4) != 0) {
    if (((byte)param_1[5] & 0xf0) == 0x10) {
      if (uStack_60 < lStack_68 + 1U) {
        puStack_70 = (undefined *)qvector_reserve(&puStack_70,puStack_70,lStack_68 + 1U,0x18);
      }
      puVar6 = (undefined8 *)(puStack_70 + lStack_68 * 0x18);
      *puVar6 = 0;
      puVar6[1] = 0;
      puVar6[2] = 0;
      lStack_68 = lStack_68 + 1;
      FUN_10002e830(puVar6,1);
      FUN_10002e830(puVar6,0x20);
      FUN_10002b430(puVar6,&UNK_10199f0cc,3);
      FUN_10002e830(puVar6,2);
      FUN_10002e830(puVar6,0x20);
    }
    if (((byte)param_1[5] & 0xf0) == 0x20) {
      if (uStack_60 < lStack_68 + 1U) {
        puStack_70 = (undefined *)qvector_reserve(&puStack_70,puStack_70,lStack_68 + 1U,0x18);
      }
      puVar6 = (undefined8 *)(puStack_70 + lStack_68 * 0x18);
      *puVar6 = 0;
      puVar6[1] = 0;
      puVar6[2] = 0;
      lStack_68 = lStack_68 + 1;
      FUN_10002e830(puVar6,1);
      FUN_10002e830(puVar6,0x20);
      FUN_10002b430(puVar6,&UNK_10199f0d0,3);
      FUN_10002e830(puVar6,2);
      FUN_10002e830(puVar6,0x20);
    }
    if (((byte)param_1[5] & 0xf0) == 0x30) {
      if (uStack_60 < lStack_68 + 1U) {
        puStack_70 = (undefined *)qvector_reserve(&puStack_70,puStack_70,lStack_68 + 1U,0x18);
      }
      puVar6 = (undefined8 *)(puStack_70 + lStack_68 * 0x18);
      *puVar6 = 0;
      puVar6[1] = 0;
      puVar6[2] = 0;
      lStack_68 = lStack_68 + 1;
      FUN_10002e830(puVar6,1);
      FUN_10002e830(puVar6,0x20);
      FUN_10002b430(puVar6,&UNK_10199f0d4,3);
      FUN_10002e830(puVar6,2);
      FUN_10002e830(puVar6,0x20);
    }
    if ((param_1[5] & 0xf0) == 0) {
      if (uStack_60 < lStack_68 + 1U) {
        puStack_70 = (undefined *)qvector_reserve(&puStack_70,puStack_70,lStack_68 + 1U,0x18);
      }
      puVar6 = (undefined8 *)(puStack_70 + lStack_68 * 0x18);
      *puVar6 = 0;
      puVar6[1] = 0;
      puVar6[2] = 0;
      lStack_68 = lStack_68 + 1;
      FUN_10002e830(puVar6,1);
      FUN_10002e830(puVar6,0x20);
      FUN_10002b430(puVar6,&UNK_10199f0d8,3);
      FUN_10002e830(puVar6,2);
      FUN_10002e830(puVar6,0x20);
    }
  }
  if (1 < uStack_80) {
    lVar7 = uStack_80 - 1;
    if (uStack_80 == 0) {
      lVar7 = 0;
    }
    uVar11 = lVar7 + 2;
    if (uStack_78 < uVar11) {
      lStack_88 = qvector_reserve(&lStack_88,lStack_88,uVar11,1);
    }
    *(undefined1 *)(lVar7 + 1 + lStack_88) = 0;
    *(undefined1 *)(lVar7 + lStack_88) = 0x20;
    uStack_80 = uVar11;
  }
  puVar6 = (undefined8 *)FUN_100071670(alStack_58,&puStack_70,&UNK_101995e74);
  puVar10 = &UNK_10198c24b;
  if (puVar6[1] != 0) {
    puVar10 = (undefined *)*puVar6;
  }
  FUN_10002b590(&lStack_88,&UNK_10199f0e0,puVar10);
  if (alStack_58[0] != 0) {
    alStack_58[1] = 0;
    qfree();
  }
  if ((uint)param_1[6] == 0xffffffff) {
    uVar9 = *(uint *)((longlong)param_1 + 0x2c);
    if (uVar9 != 0) goto code_r0x0001001893d2;
  }
  else {
    lVar7 = uStack_80 - 1;
    if (uStack_80 == 0) {
      lVar7 = 0;
    }
    uVar11 = lVar7 + 2;
    if (uStack_78 < uVar11) {
      lStack_88 = qvector_reserve(&lStack_88,lStack_88,uVar11,1);
    }
    *(undefined1 *)(lVar7 + 1 + lStack_88) = 0;
    *(undefined1 *)(lVar7 + lStack_88) = 0x2c;
    uStack_80 = uVar11;
    if (*(uint *)((longlong)param_1 + 0x2c) != 0) {
      FUN_10002b590(&lStack_88,&UNK_10199f0f8);
    }
    uVar9 = (uint)param_1[6];
code_r0x0001001893d2:
    FUN_10002b590(&lStack_88,&UNK_10199f100,uVar9);
  }
  lVar7 = uStack_80 - 1;
  if (uStack_80 == 0) {
    lVar7 = 0;
  }
  uVar11 = lVar7 + 6;
  if (uStack_78 < uVar11) {
    lStack_88 = qvector_reserve(&lStack_88,lStack_88,uVar11,1);
  }
  *(undefined1 *)(lVar7 + 5 + lStack_88) = 0;
  uStack_80 = uVar11;
  func_0x0001015f0dc6(lStack_88 + lVar7,&UNK_10199f05c,5);
  if (puStack_70 != (undefined *)0x0) {
    puVar10 = puStack_70;
    if (lStack_68 != 0) {
      lVar5 = 0;
      lVar7 = lStack_68;
      do {
        if (*(longlong *)(puVar10 + lVar5) != 0) {
          *(undefined8 *)(puVar10 + lVar5 + 8) = 0;
          qfree();
          *(undefined8 *)(puVar10 + lVar5) = 0;
          *(undefined8 *)(puVar10 + lVar5 + 0x10) = 0;
          puVar10 = puStack_70;
        }
        lVar5 = lVar5 + 0x18;
        lVar7 = lVar7 + -1;
      } while (lVar7 != 0);
    }
    lStack_68 = 0;
    qfree(puVar10);
  }
code_r0x00010018948a:
  if ((param_3 == '\0') && (1 < uStack_80)) {
    tag_remove(&lStack_88,lStack_88,0);
  }
  lVar7 = uStack_80 - 1;
  if (uStack_80 == 0) {
    lVar7 = 0;
  }
  if (param_2 != (longlong *)0x0) {
    lVar5 = *param_2;
    uVar11 = param_2[2];
    *param_2 = lStack_88;
    param_2[1] = uStack_80;
    param_2[2] = uStack_78;
    lStack_88 = lVar5;
    uStack_78 = uVar11;
  }
  if (lStack_88 != 0) {
    uStack_80 = 0;
    qfree(lStack_88);
  }
  return lVar7;
}

