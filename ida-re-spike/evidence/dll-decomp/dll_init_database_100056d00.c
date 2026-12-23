// requested: init_database
// resolved: init_database @ 100056d00


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int init_database(int param_1,undefined8 *param_2,uint *param_3)

{
  char *pcVar1;
  char cVar2;
  longlong lVar3;
  undefined8 uVar4;
  ulonglong uVar5;
  undefined8 uVar6;
  undefined *puVar7;
  int iVar8;
  undefined8 *puVar9;
  int iVar10;
  longlong lStack_148;
  longlong lStack_140;
  longlong lStack_138;
  undefined8 uStack_130;
  longlong lStack_120;
  undefined8 uStack_118;
  undefined8 uStack_110;
  longlong lStack_f8;
  undefined8 uStack_f0;
  undefined8 uStack_e8;
  undefined1 auStack_e0 [24];
  longlong alStack_c8 [17];
  byte bStack_3d;
  int iStack_3c;
  char cStack_38;
  char cStack_37;
  undefined1 uStack_36;
  char cStack_35;
  
                    /* 0x56d00  948  init_database */
  if (batch != '\0') {
    lVar3 = func_0x0001002a0730();
    *(undefined1 *)(lVar3 + 0x1d9) = 0;
  }
  uVar6 = uRam0000000101fddaa8;
  qmutex_lock(uRam0000000101fddaa8);
  iVar10 = 1;
  if (cRam0000000101fdda83 == '\0') {
    cRam0000000101fdda83 = '\x01';
    uVar4 = func_0x0001002a0730();
    FUN_1002a1470(uVar4,0);
    iVar8 = 1;
    if (1 < param_1) {
      puVar9 = param_2;
      do {
        puVar9 = puVar9 + 1;
        pcVar1 = (char *)*puVar9;
        if (*pcVar1 != '-') break;
        if (pcVar1[1] == 'd') {
          FUN_1002a1310(0,pcVar1 + 2,2);
        }
        iVar8 = iVar8 + 1;
      } while (iVar8 < param_1);
    }
  }
  qmutex_unlock(uVar6);
  cVar2 = netnode_inited();
  if (cVar2 == '\0') {
code_r0x000100056dde:
    cVar2 = '\0';
  }
  else {
    uVar5 = func_0x000100131b40();
    if ((uVar5 & 3) == 0) goto code_r0x000100056dde;
    cVar2 = '\x01';
    FUN_10009edd0();
  }
  FUN_100051fe0(&lStack_148,(longlong)param_1,param_2);
  if (cVar2 != '\0') {
    cStack_38 = '\x01';
  }
  cStack_37 = cVar2;
  iVar8 = FUN_100054ff0(&lStack_148);
  if (iVar8 != 0) goto code_r0x000100056f6d;
  cVar2 = func_0x0001003b6bc0();
  if (cVar2 == '\0') goto code_r0x000100056f6d;
  if (iStack_3c != 0) {
    iVar8 = 0;
    goto code_r0x000100056f6d;
  }
  puVar7 = &UNK_10198c24b;
  if (*(longlong *)(lStack_148 + 0x20) != 0) {
    puVar7 = *(undefined **)(lStack_148 + 0x18);
  }
  FUN_10004bc80(&UNK_1019906f8,puVar7);
  cStack_38 = FUN_100053d00(&lStack_148,&UNK_101990190);
  if (cStack_35 == '\0') {
    cVar2 = FUN_100053d00(&lStack_148,&UNK_101990158);
    if (cVar2 != '\0') goto code_r0x000100056e8e;
    if (cStack_38 == '\0') {
      iVar8 = 0;
      goto code_r0x000100056f6d;
    }
  }
  else {
code_r0x000100056e8e:
    iVar10 = 0;
  }
  iStack_3c = iVar10 + 1;
  puVar7 = &UNK_10198f3cf;
  if (iStack_3c == 2) {
    puVar7 = &UNK_101990728;
  }
  FUN_10004bc80(&UNK_101990740,puVar7);
  if (alStack_c8 != (longlong *)(lStack_148 + 0x18)) {
    lVar3 = *(longlong *)(lStack_148 + 0x20) + -1;
    if (*(longlong *)(lStack_148 + 0x20) == 0) {
      lVar3 = 0;
    }
    if (lVar3 == 0) {
      alStack_c8[1] = 0;
    }
    else {
      FUN_10002b4d0(alStack_c8,*(longlong *)(lStack_148 + 0x18));
    }
  }
  term_database();
  uStack_36 = 0;
  lStack_148 = lRam0000000101fddb40;
  *(undefined4 *)(lRam0000000101fddb40 + 900) = 0xffffffff;
  func_0x00010020bbc0(0xffffffff,0);
  *(undefined1 *)(lStack_148 + 0x9e) = 0;
  lStack_140 = *(longlong *)(lStack_148 + 0x668);
  func_0x0001003b6410(0);
  uVar6 = func_0x0001002a0730();
  FUN_10029f7e0(lStack_140 + 0x28,uVar6);
  (*_callui)(0xb4);
  iVar8 = FUN_100054ff0(&lStack_148);
code_r0x000100056f6d:
  if (param_3 != (uint *)0x0) {
    *param_3 = (uint)bStack_3d;
  }
  if (alStack_c8[6] != 0) {
    alStack_c8[7] = 0;
    func_0x0001003afc60();
    alStack_c8[6] = 0;
    alStack_c8[8] = 0;
  }
  if (alStack_c8[3] != 0) {
    alStack_c8[4] = 0;
    func_0x0001003afc60();
    alStack_c8[3] = 0;
    alStack_c8[5] = 0;
  }
  if (alStack_c8[0] != 0) {
    alStack_c8[1] = 0;
    func_0x0001003afc60();
    alStack_c8[0] = 0;
    alStack_c8[2] = 0;
  }
  FUN_100052240(auStack_e0);
  if (lStack_f8 != 0) {
    uStack_f0 = 0;
    func_0x0001003afc60();
    lStack_f8 = 0;
    uStack_e8 = 0;
  }
  if (lStack_120 != 0) {
    uStack_118 = 0;
    func_0x0001003afc60();
    lStack_120 = 0;
    uStack_110 = 0;
  }
  if (lStack_138 != 0) {
    uStack_130 = 0;
    func_0x0001003afc60();
  }
  return iVar8;
}

