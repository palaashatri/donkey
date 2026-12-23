// requested: 0x130020ce0
// resolved: FUN_130020ce0 @ 130020ce0


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

void FUN_130020ce0(longlong param_1,longlong *param_2,longlong *param_3)

{
  longlong lVar1;
  ulonglong uVar2;
  char cVar3;
  int iVar4;
  uint uVar5;
  longlong lVar6;
  char *_Str1;
  char *pcVar7;
  ulonglong uVar8;
  ulonglong uVar9;
  undefined *puVar10;
  undefined1 auStack_158 [32];
  undefined *local_138;
  undefined *local_130;
  char *local_128;
  longlong local_120;
  undefined8 local_118;
  undefined1 *local_110;
  longlong local_108;
  undefined8 local_100;
  undefined8 local_f8;
  char *local_f0 [3];
  undefined1 local_d8 [144];
  ulonglong local_48;
  
  local_48 = DAT_130078d00 ^ (ulonglong)auStack_158;
  cVar3 = is_spec_segm((char)param_3[0x17]);
  if (cVar3 != '\0') {
    return;
  }
  local_128 = (char *)0x0;
  local_120 = 0;
  local_118 = 0;
  local_110 = (undefined *)0x0;
  local_108 = 0;
  local_100 = 0;
  get_segm_name(&local_128,param_3,0);
  get_segm_class(&local_110,param_3);
  lVar1 = local_120;
  pcVar7 = local_128;
  if ((*(byte *)(*(longlong *)(param_1 + 0x18) + 4) & 1) != 0) {
    local_f0[0] = ".text";
    local_f0[1] = ".data";
    local_f0[2] = ".bss";
    uVar8 = 0;
    do {
      _Str1 = "";
      if (lVar1 != 0) {
        _Str1 = pcVar7;
      }
      iVar4 = strcmp(_Str1,local_f0[uVar8]);
      if (iVar4 == 0) {
        FUN_13001ccc0(param_2);
        goto LAB_1300210a3;
      }
      uVar8 = uVar8 + 1;
    } while (uVar8 < 3);
    validate_name(&local_128,6,1);
    local_130 = &DAT_13005beaa;
    if (local_108 != 0) {
      local_130 = local_110;
    }
    local_138 = *(undefined **)(*(longlong *)(param_1 + 0x18) + 0x30);
    FUN_13001ccc0(param_2);
    goto LAB_1300210a3;
  }
  validate_name(&local_128,6,1);
  lVar1 = *param_3;
  netnode_check(&local_f8,"$ arm segflags",0,0);
  uVar8 = netnode_altval(local_f8,lVar1,0x141);
  (**(code **)(*param_2 + 0x38))(param_2,0x1b);
  puVar10 = &DAT_13005ec2c;
  if ((char)param_3[0x17] == '\x02') {
    puVar10 = &DAT_13005ec24;
  }
  pcVar7 = "";
  if (local_120 != 0) {
    pcVar7 = local_128;
  }
  FUN_13001e920(param_2,"AREA %s, %s",pcVar7,puVar10);
  if (((char)param_3[0x17] == '\x03') && ((*(byte *)((longlong)param_3 + 0x2a) & 6) == 4)) {
    (**(code **)(*param_2 + 0x30))(param_2,", READONLY",0);
  }
  if (((char)param_3[0x17] == '\x02') && ((*(byte *)((longlong)param_3 + 0x2a) & 6) != 4)) {
    (**(code **)(*param_2 + 0x30))(param_2,", READWRITE",0);
  }
  if ((char)param_3[5] == '\0') {
    (**(code **)(*param_2 + 0x30))(param_2,", ABS",0);
  }
  else {
    uVar2 = (uVar8 & 0xffff) >> 10;
    uVar5 = (uint)uVar2 & 0x1f;
    uVar9 = (ulonglong)uVar5;
    if ((uVar2 & 0x1f) == 0) {
      switch((char)param_3[5]) {
      case '\0':
      case '\x05':
      case '\a':
        goto switchD_130020f7f_caseD_0;
      case '\x01':
        uVar9 = 0;
        break;
      case '\x02':
        uVar9 = 1;
        break;
      case '\x03':
        uVar9 = 4;
        break;
      case '\x04':
        uVar9 = 8;
        break;
      case '\x06':
        uVar9 = 0xc;
        break;
      case '\b':
        uVar9 = 5;
        break;
      case '\t':
        uVar9 = 6;
        break;
      case '\n':
        uVar9 = 3;
      }
switchD_130020f7f_default:
      FUN_13001e920(param_2,", ALIGN=%d",uVar9,puVar10);
    }
    else if (uVar5 != 2) goto switchD_130020f7f_default;
  }
switchD_130020f7f_caseD_0:
  if (*(char *)((longlong)param_3 + 0x29) == '\x06') {
    pcVar7 = ", COMMON";
    if ((*(ushort *)((longlong)param_3 + 0x2c) & 0x100) != 0) {
      pcVar7 = ", COMDEF";
    }
    (**(code **)(*param_2 + 0x30))(param_2,pcVar7,0);
  }
  if (((ushort)uVar8 >> 9 & 1) != 0) {
    FUN_13001e920(param_2,", BASED %s",
                  *(undefined8 *)
                   (*(longlong *)(*(longlong *)(param_1 + 0x10) + 0x38) +
                   (ulonglong)(*(ushort *)((longlong)param_3 + 0x2c) & 0xf) * 8),puVar10);
  }
  if ((uVar8 & 0x10) != 0) {
    (**(code **)(*param_2 + 0x30))(param_2,", PIC",0);
  }
  if ((uVar8 & 0x20) != 0) {
    (**(code **)(*param_2 + 0x30))(param_2,", REENTRANT",0);
  }
  if ((uVar8 & 0x40) != 0) {
    (**(code **)(*param_2 + 0x30))(param_2,", HALFWORD",0);
  }
  if ((char)uVar8 < '\0') {
    (**(code **)(*param_2 + 0x30))(param_2,", INTERWORK",0);
  }
  (**(code **)(*param_2 + 0x40))(param_2,0x1b);
  (**(code **)(*param_2 + 0x78))(param_2,0xffff);
LAB_1300210a3:
  uVar5 = getinf(0x2c);
  if ((uVar5 & 0x100) != 0) {
    lVar1 = *param_3;
    lVar6 = get_segm_base(param_3);
    if (lVar1 - lVar6 != 0) {
      btoa64(local_d8,0x88,lVar1 - lVar6,0);
      local_138 = *(undefined **)(*(longlong *)(param_1 + 0x18) + 0x20);
      if ((char)param_3[5] == '\0') {
        local_138 = local_d8;
        FUN_13001ccc0(param_2);
      }
      else {
        local_130 = local_d8;
        FUN_13001ccc0(param_2);
      }
    }
  }
  if (local_110 != (undefined *)0x0) {
    local_108 = 0;
    qfree();
    local_110 = (undefined *)0x0;
    local_100 = 0;
  }
  if (local_128 != (char *)0x0) {
    local_120 = 0;
    qfree();
  }
  return;
}

