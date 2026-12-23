// requested: hook_event_listener
// resolved: hook_event_listener @ 1000e4f20


undefined1
hook_event_listener(undefined4 param_1,undefined8 param_2,undefined8 param_3,undefined4 param_4)

{
  char cVar1;
  undefined1 uVar2;
  undefined8 *puVar3;
  undefined8 uVar4;
  undefined8 uVar5;
  uint uVar6;
  undefined8 *puVar7;
  longlong lVar8;
  undefined8 *puVar9;
  
                    /* 0xe4f20  894  hook_event_listener */
  puVar3 = (undefined8 *)FUN_1015ef998(0x20);
  if (puVar3 == (undefined8 *)0x0) {
    puVar9 = (undefined8 *)0x0;
  }
  else {
    *puVar3 = 0;
    puVar3[1] = param_2;
    puVar3[2] = param_3;
    *(undefined4 *)(puVar3 + 3) = param_4;
    *(undefined1 *)((longlong)puVar3 + 0x1c) = 0;
    puVar9 = puVar3;
  }
  cVar1 = func_0x00010009ef90();
  if (cVar1 == '\0') {
    lVar8 = 0;
  }
  else {
    lVar8 = *(longlong *)(lRam0000000101fddb40 + 0x690);
  }
  uVar2 = 0;
  puVar7 = puVar9;
  if ((*(byte *)(puVar9 + 3) & 1) == 0) goto code_r0x0001000e504c;
  if (lVar8 != 0) {
    if (*(char *)((longlong)puVar9 + 0x1c) == '\0') {
      puVar3 = (undefined8 *)FUN_1015ef998(0x20);
      if (puVar3 == (undefined8 *)0x0) goto code_r0x0001000e500d;
      uVar6 = *(uint *)(puVar9 + 3);
      uVar5 = puVar9[2];
      uVar4 = puVar9[1];
      *(undefined1 *)((longlong)puVar3 + 0x1c) = 0;
      puVar7 = puVar3;
    }
    else {
      puVar3 = (undefined8 *)FUN_1015ef998(0x20);
      if (puVar3 == (undefined8 *)0x0) {
code_r0x0001000e500d:
        puVar7 = (undefined8 *)0x0;
        goto code_r0x0001000e500f;
      }
      uVar5 = puVar9[2];
      uVar4 = puVar9[1];
      uVar6 = *(uint *)(puVar9 + 3) | 1;
      *(undefined1 *)((longlong)puVar3 + 0x1c) = 1;
      puVar7 = puVar3;
    }
    *(uint *)(puVar7 + 3) = uVar6;
    puVar7[2] = uVar5;
    puVar7[1] = uVar4;
    *puVar7 = 0;
    puVar3 = puVar7;
  }
code_r0x0001000e500f:
  if (lRam0000000101fddb78 != 0) {
    qmutex_lock();
  }
  uVar2 = FUN_1000e3dd0(0x101fddb80,param_1,puVar9,0,puVar3);
  if (lRam0000000101fddb78 != 0) {
    qmutex_unlock();
  }
code_r0x0001000e504c:
  if (lVar8 != 0) {
    cVar1 = FUN_1000e3dd0(lVar8 + 8,param_1,puVar7,0,puVar3);
    if (cVar1 != '\0') {
      uVar2 = 1;
    }
  }
  return uVar2;
}

