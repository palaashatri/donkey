// requested: 0x130011050
// resolved: FUN_130011050 @ 130011050


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_130011050(longlong param_1,undefined8 param_2,undefined8 *param_3)

{
  longlong *plVar1;
  longlong *plVar2;
  undefined8 *puVar3;
  undefined4 *puVar4;
  code *pcVar5;
  char cVar6;
  int iVar7;
  undefined4 uVar8;
  longlong lVar9;
  longlong lVar10;
  undefined *puVar11;
  char *pcVar12;
  longlong lVar13;
  undefined *puVar14;
  longlong unaff_GS_OFFSET;
  undefined1 auStack_168 [32];
  undefined4 uStack_148;
  undefined *puStack_138;
  longlong lStack_130;
  undefined8 uStack_128;
  undefined8 uStack_118;
  undefined8 uStack_110;
  undefined8 uStack_108;
  undefined8 uStack_100;
  undefined8 uStack_f8;
  undefined2 uStack_f0;
  undefined4 uStack_ee;
  undefined8 uStack_e8;
  undefined8 uStack_e0;
  undefined8 uStack_d8;
  undefined8 uStack_d0;
  undefined8 uStack_c8;
  undefined8 uStack_c0;
  undefined8 uStack_b8;
  undefined8 uStack_b0;
  undefined8 uStack_a8;
  undefined8 uStack_a0;
  undefined8 uStack_98;
  undefined8 uStack_90;
  undefined8 uStack_88;
  undefined8 uStack_80;
  undefined8 uStack_78;
  undefined8 uStack_70;
  undefined8 uStack_68;
  undefined1 uStack_60;
  undefined4 uStack_5c;
  undefined *puStack_58;
  longlong *plStack_50;
  ulonglong uStack_48;
  
  uStack_48 = _DAT_130024400 ^ (ulonglong)auStack_168;
  plVar1 = (longlong *)(param_1 + 0x80);
  *(undefined4 *)(param_1 + 0x210) = *(undefined4 *)(param_1 + 0xd0);
  switch(param_2) {
  case 0:
    func_0x0001300126ac(param_1 + 0x78,&UNK_130017148,0,1);
    func_0x0001300126a6(3,0x20,0);
    uVar8 = func_0x000130012706(&UNK_130016ab0);
    *(undefined4 *)(param_1 + 0x1f0) = uVar8;
    uVar8 = func_0x000130012712(&UNK_130016b10);
    *(undefined4 *)(param_1 + 500) = uVar8;
    func_0x00013001271e(*(undefined4 *)(param_1 + 0x1f0),uVar8);
    goto code_r0x000130011118;
  case 1:
    if (*(int *)(param_1 + 0x1f0) != -1) {
      func_0x00013001270c();
    }
    if (*(int *)(param_1 + 500) != -1) {
      func_0x000130012718();
    }
    func_0x000130012754(uRam0000000130024480);
    goto code_r0x000130011118;
  case 2:
    switch(*(undefined4 *)param_3) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
      *(undefined4 *)(param_1 + 0x1ec) = *(undefined4 *)param_3;
      break;
    default:
      goto code_r0x00013001176b;
    }
  default:
    goto code_r0x000130011118;
  case 4:
    func_0x00013001275a(0,0x51,0);
    func_0x00013001275a(0,0x52,0);
    (**(code **)(*plVar1 + 0x48))(plVar1,param_1 + 0xe8,0x104);
    puStack_58 = &UNK_130016fb0;
    plStack_50 = plVar1;
    cVar6 = func_0x000130012772(param_1 + 0x88,param_1 + 0xe8,&puStack_58);
    if (cVar6 != '\0') {
      lVar13 = func_0x0001300126dc(&UNK_130017150);
      if (lVar13 == 0) {
        uStack_108 = 0;
        uStack_100 = 0;
        uStack_f8 = 0;
        uStack_f0 = 0;
        uStack_ee = 0;
        uStack_5c = 0xffffffff;
        uStack_e0 = _UNK_130017180;
        uStack_d8 = _UNK_130017188;
        uStack_d0 = _UNK_130017180;
        uStack_c8 = _UNK_130017188;
        uStack_c0 = _UNK_130017180;
        uStack_b8 = _UNK_130017188;
        uStack_b0 = _UNK_130017180;
        uStack_a8 = _UNK_130017188;
        uStack_a0 = _UNK_130017180;
        uStack_98 = _UNK_130017188;
        uStack_90 = _UNK_130017180;
        uStack_88 = _UNK_130017188;
        uStack_80 = _UNK_130017180;
        uStack_78 = _UNK_130017188;
        uStack_70 = _UNK_130017180;
        uStack_68 = _UNK_130017188;
        uStack_118 = 0;
        uStack_110 = 0x400;
        uStack_60 = 0xc;
        uStack_e8 = func_0x0001300126ca(0);
        cVar6 = func_0x0001300126d0(&uStack_118,&UNK_130017150,0,1);
        if (cVar6 == '\0') {
          FUN_130012320(&UNK_130017158);
        }
      }
      puVar11 = &UNK_1300165eb;
      if (*(longlong *)(param_1 + 0x90) != 0) {
        puVar11 = *(undefined **)(param_1 + 0x88);
      }
      FUN_130011e80(plVar1,puVar11,7);
    }
    goto code_r0x000130011118;
  case 5:
    func_0x00013001275a(0,0x51,0);
    func_0x00013001275a(0,0x52,0);
    puStack_138 = (undefined *)0x0;
    lStack_130 = 0;
    uStack_128 = 0;
    lVar13 = func_0x0001300126b2(**(undefined8 **)(param_1 + 0xd8),&puStack_138,0,0x53);
    if (-1 < lVar13) {
      puVar11 = &UNK_1300165eb;
      if (lStack_130 != 0) {
        puVar11 = puStack_138;
      }
      uStack_148 = 0x53;
      func_0x0001300126b8(**(undefined8 **)(param_1 + 0xd8),0xffffffffffffffff,puVar11,0);
      func_0x0001300126be(**(undefined8 **)(param_1 + 0xd8),0,0x53);
    }
    if (puStack_138 != (undefined *)0x0) {
      lStack_130 = 0;
      func_0x000130012586();
    }
code_r0x000130011340:
    func_0x0001300126b2(*(undefined8 *)(param_1 + 0x78),param_1 + 0x88,0xffffffffffffffff,0x53);
    plVar1 = (longlong *)(param_1 + 0xa0);
    if (*plVar1 != 0) {
      FUN_130011d40(plVar1,0);
      func_0x000130012586(*plVar1);
      *plVar1 = 0;
      *(undefined8 *)(param_1 + 0xb0) = 0;
    }
    plVar2 = (longlong *)(param_1 + 0x80);
    (**(code **)(*plVar2 + 0x48))(plVar2,param_1 + 0xe8,0x104);
    puStack_58 = &UNK_130016fa0;
    plStack_50 = plVar2;
    func_0x00013001276c(plVar1,param_1 + 0x88,param_1 + 0xe8,&puStack_58);
    *(undefined4 *)(param_1 + 0xd0) = *(undefined4 *)(param_1 + 0x210);
    goto code_r0x000130011118;
  case 10:
    FUN_130005f60(param_1,*param_3);
    break;
  case 0xb:
    FUN_13000e460(param_1,*param_3);
    break;
  case 0xc:
    FUN_13000fbf0(param_1,*param_3);
    break;
  case 0xd:
    FUN_13000fa60(param_1,*param_3);
    break;
  case 0xe:
    FUN_13000fd50(param_1,*param_3,param_3[1]);
    break;
  case 0x11:
    FUN_1300101a0(*param_3);
    break;
  case 0x12:
    func_0x0001300102d0(*param_3);
    break;
  case 0x13:
    func_0x000130010600(*param_3,param_3[1]);
    break;
  case 0x14:
    FUN_13000fa20(param_1,*param_3,*(undefined1 *)(param_3 + 1));
    break;
  case 0x22:
    goto code_r0x000130011118;
  case 0x23:
    goto code_r0x000130011118;
  case 0x26:
    goto code_r0x000130011118;
  case 0x28:
    FUN_13000f280(*param_3,param_3[1]);
    break;
  case 0x2b:
    FUN_13000e970(param_1,*param_3);
    break;
  case 0x2e:
    puVar4 = (undefined4 *)*param_3;
    uVar8 = func_0x000130010750(param_3[1],param_3[2]);
    *puVar4 = uVar8;
    break;
  case 0x3c:
    puVar4 = (undefined4 *)*param_3;
    uVar8 = func_0x00013000f260(param_1,param_3[1]);
    *puVar4 = uVar8;
    break;
  case 0x56:
    lVar13 = *(longlong *)(param_1 + 0x10);
    lVar9 = func_0x00013001265e(1,&puStack_58,0x10);
    if (lVar9 == 0) {
      puStack_58 = (undefined *)((ulonglong)puStack_58 & 0xffffffffffffff00);
    }
    puStack_138 = (undefined *)0x0;
    lStack_130 = 0;
    uStack_128 = 0;
    lVar10 = func_0x000130013810(&puStack_58);
    lVar9 = lVar10 + 1;
    puVar11 = (undefined *)0x0;
    if (lVar9 != 0) {
      puVar11 = (undefined *)func_0x00013001258c(&puStack_138,0,lVar9,1);
      puStack_138 = puVar11;
    }
    lStack_130 = lVar9;
    func_0x0001300137f8(puVar11,&puStack_58,lVar10);
    puVar11 = puStack_138;
    puStack_138[lVar10] = 0;
    lVar9 = 0;
    puVar3 = *(undefined8 **)(lVar13 + 0x18);
    pcVar12 = (char *)*puVar3;
    while (pcVar12 != (char *)0x0) {
      if (*pcVar12 == '-') {
        pcVar12 = pcVar12 + 1;
      }
      puVar14 = &UNK_1300165eb;
      if (lStack_130 != 0) {
        puVar14 = puVar11;
      }
      iVar7 = func_0x000130013816(puVar14,pcVar12);
      if (iVar7 == 0) {
        if (puVar11 != (undefined *)0x0) {
          lStack_130 = 0;
          func_0x000130012586(puVar11);
        }
        *(int *)(param_1 + 0x1ec) = (int)lVar9;
        *(undefined4 *)(param_1 + 0xd0) = 0;
        goto code_r0x000130011340;
      }
      lVar9 = lVar9 + 1;
      pcVar12 = (char *)puVar3[lVar9];
    }
    if (*under_debugger_exref != (code)0x0) {
      pcVar5 = (code *)swi(3);
      (*pcVar5)();
      return;
    }
    func_0x000130012568(0x2860);
code_r0x00013001176b:
    if (*under_debugger_exref == (code)0x0) {
      func_0x000130012568(0x285f);
      pcVar5 = (code *)swi(3);
      (*pcVar5)();
      return;
    }
    pcVar5 = (code *)swi(3);
    (*pcVar5)();
    return;
  case 0x5e:
    FUN_1300123d0(*param_3);
    goto code_r0x000130011118;
  case 0x5f:
    func_0x0001300126ac(param_1 + 0x78,&UNK_130017148,0,1);
code_r0x000130011118:
    break;
  case 0x60:
    if ((*(int *)(*(longlong *)(*(longlong *)(unaff_GS_OFFSET + 0x58) + (ulonglong)__tls_index * 8)
                 + 4) < iRam00000001300244a0) &&
       (FUN_1300128f8(0x1300244a0), iRam00000001300244a0 == -1)) {
      uRam0000000130024488 = *(undefined8 *)(param_1 + 0x78);
      uRam0000000130024490 = 0x53;
      uRam0000000130024498 = 0xffffffffffffffff;
      FUN_13001288c(0x1300244a0);
    }
    func_0x000130012760(param_3,0x130024488,1);
  }
  FUN_130012830(uStack_48 ^ (ulonglong)auStack_168);
  return;
}

