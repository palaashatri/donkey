// requested: dto_init
// resolved: dto_init @ 1001e24a0


void dto_init(undefined4 *param_1,byte param_2)

{
  undefined1 uVar1;
  undefined2 uVar2;
  byte bVar3;
  
                    /* 0x1e24a0  376  dto_init */
  *param_1 = 0x10;
  *(byte *)(param_1 + 1) = param_2;
  bVar3 = param_2 ^ 1;
  *(byte *)((longlong)param_1 + 5) = bVar3 * '\x02';
  *(byte *)((longlong)param_1 + 6) = bVar3;
  *(byte *)((longlong)param_1 + 7) = bVar3 * '\x10' + '\x18';
  *(byte *)(param_1 + 2) = bVar3 * '\x10';
  uVar1 = 0;
  if (param_2 == 0) {
    uVar1 = 3;
  }
  *(undefined1 *)((longlong)param_1 + 9) = uVar1;
  uVar2 = 0x28;
  if (param_2 == 0) {
    uVar2 = 0x84;
  }
  *(undefined2 *)((longlong)param_1 + 10) = uVar2;
  *(undefined2 *)(param_1 + 3) = 0;
  *(undefined1 *)((longlong)param_1 + 0xe) = 1;
  return;
}

