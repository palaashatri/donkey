// requested: create_16bit_data
// resolved: create_16bit_data @ 10007ba80


void create_16bit_data(undefined8 param_1,ulonglong param_2)

{
  longlong lVar1;
  char cVar2;
  uint uVar3;
  undefined8 uVar4;
  undefined1 auStack_48 [56];
  undefined8 uStack_10;
  
                    /* 0x7ba80  211  create_16bit_data */
  lVar1 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  if (*(int *)(*(longlong *)(lVar1 + 0x10) + 0x10) != *(int *)(*(longlong *)(lVar1 + 0x10) + 0x14))
  {
    cVar2 = FUN_1000835c0(lVar1,param_1);
    if (cVar2 != '\x02') {
      uVar3 = *(uint *)(*(longlong *)(lVar1 + 0x10) + 0x14);
      goto code_r0x00010007bad7;
    }
  }
  uVar3 = *(uint *)(*(longlong *)(lVar1 + 0x10) + 0x10);
code_r0x00010007bad7:
  uStack_10 = 0;
  if (uVar3 < 9) {
    uVar4 = 0x10000000;
  }
  else {
    param_2 = param_2 / (uVar3 >> 3);
    uVar4 = 0;
  }
  FUN_100068080(*(undefined8 *)(lRam0000000101fddb40 + 0x668),param_1,uVar4,param_2,
                0xffffffffffffffff,auStack_48);
  return;
}

