// requested: qregexec
// resolved: qregexec @ 1003d3750


undefined4
qregexec(longlong param_1,undefined8 param_2,longlong param_3,longlong param_4,undefined4 param_5)

{
  undefined8 uVar1;
  undefined4 uVar2;
  longlong lVar3;
  undefined4 *puVar4;
  
                    /* 0x3d3750  1413  qregexec */
  uVar1 = *(undefined8 *)(param_1 + 0x18);
  lVar3 = qcalloc(8,param_3);
  uVar2 = FUN_1004077b0(uVar1,param_2,param_3,lVar3,param_5);
  if (param_3 != 0) {
    puVar4 = (undefined4 *)(param_4 + 4);
    do {
      puVar4[-1] = *(undefined4 *)((lVar3 - param_4) + -4 + (longlong)puVar4);
      *puVar4 = *(undefined4 *)((lVar3 - param_4) + (longlong)puVar4);
      puVar4 = puVar4 + 2;
      param_3 = param_3 + -1;
    } while (param_3 != 0);
  }
  qfree(lVar3);
  return uVar2;
}

