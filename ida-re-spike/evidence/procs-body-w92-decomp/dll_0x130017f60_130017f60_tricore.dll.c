// requested: 0x130017f60
// resolved: FUN_130017f60 @ 130017f60


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

ulonglong FUN_130017f60(longlong param_1,undefined8 param_2,undefined *param_3,undefined8 param_4)

{
  char cVar1;
  int iVar2;
  longlong lVar3;
  ulonglong uVar4;
  longlong lVar5;
  ulonglong uVar6;
  ulonglong uVar7;
  ulonglong uVar8;
  byte bVar9;
  ulonglong uVar10;
  undefined1 auStack_1d8 [32];
  undefined8 local_1b8 [2];
  longlong local_1a8;
  undefined2 local_1a0;
  char local_197;
  undefined1 local_190 [16];
  ulonglong local_180;
  undefined1 local_168 [8];
  ulonglong local_160;
  ulonglong local_158;
  ulonglong local_130;
  ulonglong local_48;
  
  local_48 = DAT_1300270c0 ^ (ulonglong)auStack_1d8;
  FUN_1300144d0(local_1b8);
  iVar2 = decode_insn(local_1b8,param_2);
  if (iVar2 < 1) {
    return 0xffffffffffffffff;
  }
  uVar10 = 0xffffffffffffffff;
  switch(local_1a0) {
  case 0x1e:
  case 0x1f:
  case 0x42:
  case 0x43:
  case 0x49:
  case 0x4a:
  case 0x5a:
  case 0xcd:
  case 0xce:
    uVar10 = local_180;
    break;
  case 0x20:
  case 0x48:
  case 0x4c:
  case 0xcf:
    uVar10 = FUN_130017790(param_1,(longlong)local_190,param_3,param_4);
    uVar10 = *(ulonglong *)(*(longlong *)(param_1 + 0x20) + 0x10) & uVar10;
    break;
  case 0x21:
  case 0x22:
  case 0x23:
  case 0x24:
  case 0x25:
  case 0x26:
  case 0x27:
  case 0x28:
  case 0x29:
  case 0x2a:
  case 0x2b:
  case 0x2c:
  case 0x2d:
  case 0x2e:
  case 0x2f:
  case 0x30:
  case 0x31:
  case 0x32:
  case 0x33:
  case 0x34:
  case 0x35:
  case 0x36:
  case 0x37:
  case 0x38:
  case 0x39:
  case 0x3a:
  case 0x3b:
  case 0x3c:
  case 0x3d:
  case 0x3e:
  case 0x3f:
  case 0x40:
  case 0x41:
  case 0x54:
  case 0x55:
  case 0x56:
  case 0x57:
  case 0x58:
  case 0x5b:
  case 0x5c:
  case 0x5d:
  case 0x5e:
  case 0x5f:
  case 0x60:
  case 0x61:
  case 0x62:
  case 99:
  case 100:
  case 0x65:
  case 0x66:
  case 0x67:
  case 0x68:
  case 0x69:
  case 0x6a:
  case 0x6b:
  case 0x6c:
  case 0x6d:
  case 0x6e:
  case 0x6f:
  case 0x70:
  case 0x71:
  case 0x72:
  case 0x73:
  case 0x74:
  case 0x75:
  case 0x76:
  case 0x77:
  case 0x78:
  case 0x79:
  case 0x7a:
  case 0x7b:
  case 0x7c:
  case 0x7d:
  case 0x7e:
  case 0x7f:
  case 0x80:
  case 0x81:
  case 0x82:
  case 0x83:
  case 0x84:
  case 0x85:
  case 0x86:
  case 0x87:
  case 0x88:
  case 0x89:
  case 0x8a:
  case 0x8b:
  case 0x8c:
  case 0x8d:
  case 0x8e:
  case 0x8f:
  case 0x90:
  case 0x91:
  case 0x92:
  case 0x93:
  case 0x94:
  case 0x95:
  case 0x96:
  case 0x98:
  case 0x99:
  case 0x9a:
  case 0x9b:
  case 0x9c:
  case 0x9d:
  case 0x9e:
  case 0x9f:
  case 0xa0:
  case 0xa1:
  case 0xa2:
  case 0xa3:
  case 0xa4:
  case 0xa5:
  case 0xa6:
  case 0xa7:
  case 0xa8:
  case 0xa9:
  case 0xaa:
  case 0xab:
  case 0xac:
  case 0xad:
  case 0xae:
  case 0xaf:
  case 0xb0:
  case 0xb1:
  case 0xb2:
  case 0xb3:
  case 0xb4:
  case 0xb5:
  case 0xb6:
  case 0xb7:
  case 0xb8:
  case 0xb9:
  case 0xba:
  case 0xbb:
  case 0xbc:
  case 0xbd:
  case 0xbe:
  case 0xbf:
  case 0xc0:
  case 0xc1:
  case 0xc2:
  case 0xc3:
  case 0xc4:
  case 0xc5:
  case 0xc6:
  case 199:
  case 200:
  case 0xc9:
  case 0xca:
  case 0xcb:
  case 0xcc:
  case 0xd1:
  case 0xd2:
  case 0xd3:
  case 0xd4:
  case 0xd5:
  case 0xd6:
  case 0xd7:
  case 0xd8:
  case 0xd9:
  case 0xda:
  case 0xdb:
  case 0xdc:
  case 0xdd:
  case 0xde:
  case 0xdf:
  case 0xe0:
  case 0xe1:
  case 0xe2:
  case 0xe3:
  case 0xe4:
  case 0xe5:
  case 0xe6:
  case 0xe7:
  case 0xe8:
  case 0xe9:
  case 0xea:
  case 0xeb:
  case 0xec:
  case 0xed:
  case 0xee:
  case 0xef:
  case 0xf0:
  case 0xf1:
  case 0xf2:
  case 0xf3:
  case 0xf4:
  case 0xf5:
  case 0xf6:
  case 0xf7:
  case 0xf8:
  case 0xf9:
  case 0xfa:
    break;
  case 0x44:
    lVar3 = FUN_130017790(param_1,(longlong)local_190,param_3,param_4);
    lVar5 = FUN_1300177f0(param_1,(longlong)local_168,param_3,param_4);
    if (lVar3 == lVar5) {
      uVar10 = local_130;
    }
    break;
  case 0x45:
    uVar4 = FUN_130017790(param_1,(longlong)local_190,param_3,param_4);
    uVar8 = FUN_1300177f0(param_1,(longlong)local_168,param_3,param_4);
    bVar9 = 0;
    uVar6 = 0;
    do {
      uVar7 = 0;
      do {
        cVar1 = *(char *)(*(longlong *)((longlong)&PTR_DAT_13001f7d0 + uVar6) + uVar7);
        if ((cVar1 == '\0') || ((&DAT_13001f8a0)[uVar7] != cVar1)) goto LAB_1300182e5;
        uVar7 = uVar7 + 1;
      } while (uVar7 < 2);
      if ((uVar7 == 2) &&
         (*(char *)(*(longlong *)((longlong)&PTR_DAT_13001f7d0 + uVar6) + 2) == '\0'))
      goto LAB_1300182f8;
LAB_1300182e5:
      bVar9 = bVar9 + 1;
      uVar6 = uVar6 + 8;
    } while (uVar6 < 0xb8);
    bVar9 = 0;
LAB_1300182f8:
    if ((int)local_197 == (uint)bVar9) {
      if (uVar8 <= uVar4) {
        uVar10 = local_130;
      }
    }
    else if ((longlong)uVar8 <= (longlong)uVar4) {
      uVar10 = local_130;
    }
    break;
  case 0x46:
    lVar3 = FUN_130017790(param_1,(longlong)local_190,param_3,param_4);
    if (-1 < lVar3) {
      uVar10 = local_158;
    }
    break;
  case 0x47:
    lVar3 = FUN_130017790(param_1,(longlong)local_190,param_3,param_4);
    if (0 < lVar3) {
      uVar10 = local_158;
    }
    break;
  case 0x4b:
    lVar3 = FUN_130017790(param_1,(longlong)local_190,param_3,param_4);
    if (lVar3 < 1) {
      uVar10 = local_158;
    }
    break;
  case 0x4d:
    uVar4 = FUN_130017790(param_1,(longlong)local_190,param_3,param_4);
    uVar8 = FUN_1300177f0(param_1,(longlong)local_168,param_3,param_4);
    bVar9 = 0;
    uVar6 = 0;
    do {
      uVar7 = 0;
      do {
        cVar1 = *(char *)(*(longlong *)((longlong)&PTR_DAT_13001f7d0 + uVar6) + uVar7);
        if ((cVar1 == '\0') || ((&DAT_13001f8a0)[uVar7] != cVar1)) goto LAB_130018395;
        uVar7 = uVar7 + 1;
      } while (uVar7 < 2);
      if ((uVar7 == 2) &&
         (*(char *)(*(longlong *)((longlong)&PTR_DAT_13001f7d0 + uVar6) + 2) == '\0'))
      goto LAB_1300183a8;
LAB_130018395:
      bVar9 = bVar9 + 1;
      uVar6 = uVar6 + 8;
    } while (uVar6 < 0xb8);
    bVar9 = 0;
LAB_1300183a8:
    if ((int)local_197 == (uint)bVar9) {
      if (uVar4 < uVar8) {
        uVar10 = local_130;
      }
    }
    else if ((longlong)uVar4 < (longlong)uVar8) {
      uVar10 = local_130;
    }
    break;
  case 0x4e:
    lVar3 = FUN_130017790(param_1,(longlong)local_190,param_3,param_4);
    if (lVar3 < 0) {
      uVar10 = local_158;
    }
    break;
  case 0x4f:
  case 0x50:
  case 0x51:
    lVar3 = FUN_130017790(param_1,(longlong)local_190,param_3,param_4);
    lVar5 = FUN_1300177f0(param_1,(longlong)local_168,param_3,param_4);
    if (lVar3 != lVar5) {
      uVar10 = local_130;
    }
    break;
  case 0x52:
    uVar4 = FUN_130017790(param_1,(longlong)local_190,param_3,param_4);
    bVar9 = 0;
    uVar8 = 0;
    do {
      uVar6 = 0;
      do {
        cVar1 = *(char *)(*(longlong *)((longlong)&PTR_DAT_13001f7d0 + uVar8) + uVar6);
        if ((cVar1 == '\0') || ((&DAT_13001f8a8)[uVar6] != cVar1)) goto LAB_130018085;
        uVar6 = uVar6 + 1;
      } while (uVar6 < 2);
      if ((uVar6 == 2) &&
         (*(char *)(*(longlong *)((longlong)&PTR_DAT_13001f7d0 + uVar8) + 2) == '\0'))
      goto LAB_130018098;
LAB_130018085:
      bVar9 = bVar9 + 1;
      uVar8 = uVar8 + 8;
    } while (uVar8 < 0xb8);
    bVar9 = 0;
LAB_130018098:
    if ((int)local_197 == (uint)bVar9) {
      if ((uVar4 >> (local_160 & 0x3f) & 1) != 0) {
        uVar10 = local_130;
      }
    }
    else if (uVar4 != 0) {
      uVar10 = local_158;
    }
    break;
  case 0x53:
    uVar4 = FUN_130017790(param_1,(longlong)local_190,param_3,param_4);
    bVar9 = 0;
    uVar8 = 0;
    do {
      uVar6 = 0;
      do {
        cVar1 = *(char *)(*(longlong *)((longlong)&PTR_DAT_13001f7d0 + uVar8) + uVar6);
        if ((cVar1 == '\0') || ((&DAT_13001f8a8)[uVar6] != cVar1)) goto LAB_130018125;
        uVar6 = uVar6 + 1;
      } while (uVar6 < 2);
      if ((uVar6 == 2) &&
         (*(char *)(*(longlong *)((longlong)&PTR_DAT_13001f7d0 + uVar8) + 2) == '\0'))
      goto LAB_130018138;
LAB_130018125:
      bVar9 = bVar9 + 1;
      uVar8 = uVar8 + 8;
    } while (uVar8 < 0xb8);
    bVar9 = 0;
LAB_130018138:
    if ((int)local_197 == (uint)bVar9) {
      if ((uVar4 >> (local_160 & 0x3f) & 1) == 0) {
        uVar10 = local_130;
      }
    }
    else if (uVar4 == 0) {
      uVar10 = local_158;
    }
    break;
  case 0x59:
    lVar3 = FUN_130017790(param_1,(longlong)local_190,param_3,param_4);
    if (lVar3 != 0) {
      uVar10 = local_158;
    }
    break;
  case 0x97:
  case 0xd0:
    lVar3 = (*(code *)param_3)(*(undefined8 *)
                                (*(longlong *)(*(longlong *)(param_1 + 0x10) + 0x38) + 0xd8),param_4
                              );
    uVar10 = *(ulonglong *)(lVar3 + 8);
    break;
  case 0xfb:
    lVar3 = FUN_130017790(param_1,(longlong)local_190,param_3,param_4);
    uVar10 = *(ulonglong *)(*(longlong *)(param_1 + 0x20) + 0x10) & lVar3 + local_1a8 &
             0xfffffffffffffffe;
    break;
  default:
    goto LAB_130018429;
  }
LAB_130018429:
  return uVar10;
}

