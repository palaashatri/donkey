// requested: register_post_event_visitor
// resolved: register_post_event_visitor @ 1000e5310


undefined1 register_post_event_visitor(undefined4 param_1,undefined8 param_2,longlong param_3)

{
  char cVar1;
  undefined1 uVar2;
  undefined8 *puVar3;
  undefined8 *puVar4;
  undefined8 uVar5;
  undefined8 uVar6;
  uint uVar7;
  longlong lVar8;
  
                    /* 0xe5310  1549  register_post_event_visitor */
  puVar3 = (undefined8 *)FUN_1015ef998(0x20);
  if (puVar3 == (undefined8 *)0x0) {
    puVar3 = (undefined8 *)0x0;
  }
  else {
    *puVar3 = 0;
    puVar3[1] = param_2;
    puVar3[2] = param_3;
    *(uint *)(puVar3 + 3) = (uint)(param_3 == 0);
    *(undefined1 *)((longlong)puVar3 + 0x1c) = 0;
  }
  cVar1 = func_0x00010009ef90();
  if (cVar1 == '\0') {
    lVar8 = 0;
  }
  else {
    lVar8 = *(longlong *)(lRam0000000101fddb40 + 0x690);
  }
  uVar2 = 0;
  puVar4 = puVar3;
  if ((*(byte *)(puVar3 + 3) & 1) == 0) goto code_r0x0001000e543a;
  if (lVar8 != 0) {
    if (*(char *)((longlong)puVar3 + 0x1c) == '\0') {
      puVar4 = (undefined8 *)FUN_1015ef998(0x20);
      if (puVar4 == (undefined8 *)0x0) goto code_r0x0001000e53fb;
      uVar7 = *(uint *)(puVar3 + 3);
      uVar6 = puVar3[2];
      uVar5 = puVar3[1];
      *(undefined1 *)((longlong)puVar4 + 0x1c) = 0;
    }
    else {
      puVar4 = (undefined8 *)FUN_1015ef998(0x20);
      if (puVar4 == (undefined8 *)0x0) {
code_r0x0001000e53fb:
        puVar4 = (undefined8 *)0x0;
        goto code_r0x0001000e53fd;
      }
      uVar6 = puVar3[2];
      uVar5 = puVar3[1];
      uVar7 = *(uint *)(puVar3 + 3) | 1;
      *(undefined1 *)((longlong)puVar4 + 0x1c) = 1;
    }
    *(uint *)(puVar4 + 3) = uVar7;
    puVar4[2] = uVar6;
    puVar4[1] = uVar5;
    *puVar4 = 0;
  }
code_r0x0001000e53fd:
  if (lRam0000000101fddb78 != 0) {
    qmutex_lock();
  }
  uVar2 = FUN_1000e3dd0(0x101fddb80,param_1,puVar3,1);
  if (lRam0000000101fddb78 != 0) {
    qmutex_unlock();
  }
code_r0x0001000e543a:
  if (lVar8 != 0) {
    cVar1 = FUN_1000e3dd0(lVar8 + 8,param_1,puVar4,1);
    if (cVar1 != '\0') {
      uVar2 = 1;
    }
  }
  return uVar2;
}

