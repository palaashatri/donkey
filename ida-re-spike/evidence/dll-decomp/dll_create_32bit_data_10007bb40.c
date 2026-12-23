// requested: create_32bit_data
// resolved: create_32bit_data @ 10007bb40


void create_32bit_data(undefined8 param_1,ulonglong param_2)

{
  longlong lVar1;
  char cVar2;
  undefined8 uVar3;
  uint uVar4;
  undefined1 auStack_48 [56];
  undefined8 uStack_10;
  
                    /* 0x7bb40  212  create_32bit_data */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  if (*(int *)(*(longlong *)(lVar1 + 0x10) + 0x10) != *(int *)(*(longlong *)(lVar1 + 0x10) + 0x14))
  {
    cVar2 = FUN_1000835c0(lVar1,param_1);
    if (cVar2 != '\x02') {
      uVar4 = *(uint *)(*(longlong *)(lVar1 + 0x10) + 0x14);
      goto code_r0x00010007bb92;
    }
  }
  uVar4 = *(uint *)(*(longlong *)(lVar1 + 0x10) + 0x10);
code_r0x00010007bb92:
  uVar3 = 0x20000000;
  if (8 < uVar4) {
    param_2 = param_2 / (uVar4 >> 3);
    uVar3 = 0;
    if (uVar4 < 0x11) {
      uVar3 = 0x10000000;
    }
  }
  uStack_10 = 0;
  FUN_100068080(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_1,uVar3,param_2,
                0xffffffffffffffff,auStack_48);
  return;
}

