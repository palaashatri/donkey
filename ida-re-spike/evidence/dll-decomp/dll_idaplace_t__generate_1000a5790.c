// requested: idaplace_t__generate
// resolved: idaplace_t__generate @ 1000a5790


undefined4
idaplace_t__generate
          (longlong param_1,undefined8 param_2,undefined8 param_3,byte *param_4,int *param_5,
          undefined8 param_6,undefined4 param_7)

{
  undefined8 uVar1;
  char cVar2;
  undefined4 uVar3;
  uint uVar4;
  longlong lVar5;
  longlong lVar6;
  byte bVar7;
  int aiStackX_8 [2];
  
                    /* 0xa5790  911  idaplace_t__generate */
  uVar1 = *(undefined8 *)(param_1 + 0x10);
  uVar3 = generate_disassembly(param_2,param_3,uVar1,param_7,0);
  lVar6 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  lVar5 = FUN_10013ab00(lVar6 + 0x538,uVar1);
  if ((lVar5 == 0) || (*(char *)(lVar5 + 0xb8) != '\x01')) {
    uVar4 = FUN_10006d8f0(lVar6,uVar1,0);
    if ((uVar4 & 0x600) == 0x400) {
      bVar7 = 6;
    }
    else if ((uVar4 & 0x600) == 0x600) {
      lVar6 = FUN_10021b5c0(lVar6,uVar1);
      if (lVar6 == 0) {
        bVar7 = 5;
      }
      else if ((*(ulonglong *)(lVar6 + 0x10) & 4) == 0) {
        bVar7 = (byte)(*(ulonglong *)(lVar6 + 0x10) >> 0xd) & 8 | 4;
      }
      else {
        bVar7 = 3;
      }
    }
    else {
      bVar7 = 7;
    }
  }
  else {
    bVar7 = 8;
  }
  *param_4 = bVar7;
  aiStackX_8[0] = -1;
  lVar6 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  lVar5 = FUN_10004bce0(0x36,aiStackX_8,uVar1);
  if (lVar5 != 1) {
    lVar5 = get_current_config();
    cVar2 = netnode_charval(*(undefined8 *)(*(longlong *)(lRam0000000101fddb40 + 600) + 0x68),uVar1,
                            0x100);
    if (cVar2 == '\x01') {
      aiStackX_8[0] = *(int *)(lVar5 + 0x110);
    }
    else if (cVar2 == '\x02') {
      aiStackX_8[0] = *(int *)(lVar5 + 0x114);
    }
    else if (cVar2 == '\x03') {
      aiStackX_8[0] = *(int *)(lVar5 + 0x118);
    }
    if ((aiStackX_8[0] == -1) && (aiStackX_8[0] = get_item_color(uVar1), aiStackX_8[0] == -1)) {
      lVar5 = func_0x00010006dca0(lVar6,uVar1);
      if (lVar5 != 0) {
        aiStackX_8[0] = *(int *)(lVar5 + 0x2c);
      }
      if (aiStackX_8[0] == -1) {
        lVar5 = FUN_10021b5c0(lVar6,uVar1);
        if (lVar5 != 0) {
          aiStackX_8[0] = *(int *)(lVar5 + 0x40);
        }
        if ((aiStackX_8[0] == -1) && (lVar6 = FUN_10013ab00(lVar6 + 0x538,uVar1), lVar6 != 0)) {
          aiStackX_8[0] = *(int *)(lVar6 + 0xbc);
        }
      }
    }
  }
  *param_5 = aiStackX_8[0];
  return uVar3;
}

