// requested: init_database
// resolved: init_database @ 1000557c0


undefined4 init_database(int param_1,undefined8 *param_2,uint *param_3)

{
  char *pcVar1;
  undefined8 uVar2;
  char cVar3;
  undefined4 uVar4;
  longlong lVar5;
  undefined8 uVar6;
  ulonglong uVar7;
  int iVar8;
  undefined8 *puVar9;
  undefined1 auStack_118 [16];
  longlong lStack_108;
  undefined8 uStack_100;
  longlong lStack_f0;
  undefined8 uStack_e8;
  undefined8 uStack_e0;
  longlong lStack_c8;
  undefined8 uStack_c0;
  undefined8 uStack_b8;
  longlong lStack_b0;
  undefined8 uStack_a8;
  undefined8 uStack_a0;
  longlong lStack_98;
  undefined8 uStack_90;
  undefined8 uStack_88;
  byte bStack_3d;
  undefined1 uStack_38;
  char cStack_37;
  
                    /* 0x557c0  947  init_database */
  if (batch != '\0') {
    lVar5 = func_0x000100294960();
    *(undefined1 *)(lVar5 + 0x1d1) = 0;
  }
  uVar2 = uRam0000000101fc2bb0;
  qmutex_lock(uRam0000000101fc2bb0);
  if (cRam0000000101fc2b82 == '\0') {
    cRam0000000101fc2b82 = '\x01';
    uVar6 = func_0x000100294960();
    FUN_100295670(uVar6,0);
    iVar8 = 1;
    if (1 < param_1) {
      puVar9 = param_2;
      do {
        puVar9 = puVar9 + 1;
        pcVar1 = (char *)*puVar9;
        if (*pcVar1 != '-') break;
        if (pcVar1[1] == 'd') {
          FUN_100295510(0,pcVar1 + 2,2);
        }
        iVar8 = iVar8 + 1;
      } while (iVar8 < param_1);
    }
  }
  qmutex_unlock(uVar2);
  cVar3 = netnode_inited();
  if (cVar3 != '\0') {
    uVar7 = func_0x00010012b2c0();
    if ((uVar7 & 3) != 0) {
      cVar3 = '\x01';
      FUN_10009bcf0();
      goto code_r0x000100055897;
    }
  }
  cVar3 = '\0';
code_r0x000100055897:
  FUN_100051610(auStack_118,(longlong)param_1,param_2);
  if (cVar3 != '\0') {
    uStack_38 = 1;
  }
  cStack_37 = cVar3;
  uVar4 = FUN_100053d10(auStack_118);
  if (param_3 != (uint *)0x0) {
    *param_3 = (uint)bStack_3d;
  }
  if (lStack_98 != 0) {
    uStack_90 = 0;
    func_0x0001003a0e10();
    lStack_98 = 0;
    uStack_88 = 0;
  }
  if (lStack_b0 != 0) {
    uStack_a8 = 0;
    func_0x0001003a0e10();
    lStack_b0 = 0;
    uStack_a0 = 0;
  }
  if (lStack_c8 != 0) {
    uStack_c0 = 0;
    func_0x0001003a0e10();
    lStack_c8 = 0;
    uStack_b8 = 0;
  }
  if (lStack_f0 != 0) {
    uStack_e8 = 0;
    func_0x0001003a0e10();
    lStack_f0 = 0;
    uStack_e0 = 0;
  }
  if (lStack_108 != 0) {
    uStack_100 = 0;
    func_0x0001003a0e10();
  }
  return uVar4;
}

