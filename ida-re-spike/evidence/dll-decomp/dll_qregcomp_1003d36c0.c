// requested: qregcomp
// resolved: qregcomp @ 1003d36c0


int qregcomp(longlong param_1,undefined8 param_2,undefined4 param_3)

{
  int iVar1;
  undefined8 *puVar2;
  
                    /* 0x3d36c0  1411  qregcomp */
  puVar2 = (undefined8 *)qalloc(0x30);
  *puVar2 = 0;
  puVar2[1] = 0;
  puVar2[2] = 0;
  puVar2[3] = 0;
  puVar2[4] = 0;
  puVar2[5] = 0;
  iVar1 = FUN_100407500(puVar2,param_2,param_3);
  if (iVar1 == 0) {
    FUN_100400ea0(*puVar2,1);
  }
  *(undefined8 **)(param_1 + 0x18) = puVar2;
  *(undefined8 *)(param_1 + 8) = puVar2[3];
  return iVar1;
}

