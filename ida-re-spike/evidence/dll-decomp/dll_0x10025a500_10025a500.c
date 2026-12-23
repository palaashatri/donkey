// requested: 0x10025a500
// resolved: FUN_10025a500 @ 10025a500


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_10025a500(longlong *param_1,undefined8 param_2,longlong param_3,ushort param_4,
                  longlong param_5,longlong param_6,ulonglong param_7,ulonglong param_8)

{
  uint *puVar1;
  longlong lVar2;
  byte bVar3;
  char cVar4;
  char cVar5;
  int iVar6;
  uint uVar7;
  ulonglong uVar8;
  undefined8 uVar9;
  byte bVar10;
  ulonglong uVar11;
  undefined *puVar12;
  ulonglong uVar13;
  undefined1 auStack_188 [32];
  ulonglong uStack_168;
  ulonglong uStack_160;
  ulonglong uStack_158;
  undefined4 uStack_150;
  ulonglong uStack_148;
  ushort uStack_138;
  byte bStack_134;
  longlong lStack_128;
  longlong lStack_120;
  ulonglong uStack_118;
  ulonglong uStack_110;
  undefined8 uStack_108;
  undefined8 uStack_100;
  undefined8 uStack_f8;
  undefined1 uStack_f0;
  undefined2 uStack_ef;
  byte bStack_ed;
  undefined2 uStack_ec;
  undefined8 uStack_e8;
  undefined8 uStack_e0;
  undefined8 uStack_d8;
  undefined8 uStack_d0;
  undefined8 uStack_c8;
  undefined8 uStack_c0;
  undefined8 uStack_b8;
  undefined8 uStack_b0;
  undefined8 uStack_a8;
  undefined8 uStack_a0;
  undefined8 uStack_98;
  undefined8 uStack_90;
  undefined8 uStack_88;
  undefined8 uStack_80;
  undefined8 uStack_78;
  undefined8 uStack_70;
  undefined8 uStack_68;
  undefined1 uStack_60;
  undefined4 uStack_5c;
  ulonglong uStack_58;
  
  uStack_58 = _DAT_101fb7140 ^ (ulonglong)auStack_188;
  lStack_128 = param_3;
  if (param_3 == 0) goto code_r0x00010025a9d7;
  bVar3 = (byte)(param_4 >> 8);
  bVar10 = bVar3 & 1;
  uStack_160 = param_8;
  *(ushort *)(*(longlong *)(*param_1 + 0x668) + 0x910) = param_4;
  *(byte *)(param_1 + 1) = (byte)param_4 >> 7;
  bVar3 = bVar3 >> 1;
  uStack_138 = bVar3 & 0xff01;
  uStack_168 = param_7;
  bStack_134 = bVar10;
  if ((bVar3 & 1) == 0) {
    FUN_10004bce0(6,param_2,param_5,param_6);
    FUN_1001d1200();
  }
  else {
    *(undefined1 *)(param_1 + 1) = 0;
    FUN_10004bce0(6,param_2,param_5,param_6);
  }
  (*_callui)(0x19);
  if ((char)param_1[1] != '\0') {
    setinf(0xc,param_6);
    setinf(0xf,0xffffffffffffffff);
    getinf(0xc);
    setinf(0xe);
  }
  cVar4 = true;
  iVar6 = *(int *)(*param_1 + 0x390 + ((ulonglong)bVar10 ^ 1) * 4);
  lStack_120 = func_0x0001003bf630(param_3);
  if ((param_8 == 0) || ((ulonglong)(lStack_120 - param_5) < param_8)) {
    param_8 = lStack_120 - param_5;
  }
  param_8 = param_8 / (iVar6 + 7U >> 3);
  uVar13 = 0x100000000;
  uVar11 = *(ulonglong *)(*param_1 + 0x5c0);
  if (*(int *)(*(longlong *)(*(longlong *)(*param_1 + 0x668) + 0x18) + 0x18) == 8) {
    uVar13 = 0xffffffffffffffff;
  }
  param_7 = param_7 + param_6 * 0x10;
  uVar8 = param_7;
  if (param_7 == uVar11) {
    uVar8 = 0xffffffffffffffff;
  }
  uVar11 = uVar11 & param_7;
  if (uVar8 == 0xffffffffffffffff) {
    uVar11 = param_7;
  }
  uVar8 = uVar11 + param_8;
  if ((~uVar11 < param_8) || (uVar13 < uVar8)) {
    iVar6 = FUN_100049950(0,&UNK_1019b29f0,param_8,uVar13 - uVar11);
    cVar4 = 0 < iVar6;
    if (iVar6 < 1) goto code_r0x00010025a9d7;
    uVar8 = uVar13;
    param_8 = uVar13 - uVar11;
  }
  uVar9 = allocate_selector(param_6);
  if (((char)uStack_138 == '\0') && ((param_4 & 1) != 0)) {
    puVar12 = (undefined *)0x0;
    uStack_108 = 0;
    uStack_60 = 0;
    uStack_100 = 0;
    uStack_ec = 0x10;
    uStack_f8 = 0;
    uStack_ef = 2;
    uStack_5c = 0xffffffff;
    uStack_e0 = _UNK_10198f990;
    uStack_d8 = _UNK_10198f998;
    uStack_d0 = _UNK_10198f990;
    uStack_c8 = _UNK_10198f998;
    uStack_c0 = _UNK_10198f990;
    uStack_b8 = _UNK_10198f998;
    uStack_b0 = _UNK_10198f990;
    uStack_a8 = _UNK_10198f998;
    uStack_f0 = 1;
    uStack_a0 = _UNK_10198f990;
    uStack_98 = _UNK_10198f998;
    uStack_90 = _UNK_10198f990;
    uStack_88 = _UNK_10198f998;
    uStack_80 = _UNK_10198f990;
    uStack_78 = _UNK_10198f998;
    uStack_70 = _UNK_10198f990;
    uStack_68 = _UNK_10198f998;
    puVar1 = (uint *)(**(longlong **)(*param_1 + 0x668) + 0x388);
    uStack_118 = uVar11;
    uStack_110 = uVar8;
    uStack_e8 = uVar9;
    cVar4 = FUN_1001da1c0(**(longlong **)(*param_1 + 0x668),3,4);
    if ((cVar4 == '\0') || ((*puVar1 & 0x10000000) == 0)) {
      bStack_ed = (byte)(*puVar1 >> 2) & 1;
    }
    else {
      bStack_ed = 2;
    }
    if (bStack_134 != 0) {
      puVar12 = &UNK_101990fbc;
    }
    cVar4 = add_segm_ex(&uStack_118,0,puVar12,0);
    if (cVar4 == '\0') goto code_r0x00010025a9c1;
    if (uVar8 != 0xffffffffffffffff) goto code_r0x00010025a84f;
    func_0x00010020efa0(uVar11,0xffffffffffffffff,0);
  }
  else {
code_r0x00010025a84f:
    if (cVar4 == '\0') {
code_r0x00010025a9c1:
      FUN_10004bce0(7,0);
      goto code_r0x00010025a9d7;
    }
  }
  lVar2 = lStack_128;
  uStack_160 = CONCAT44(uStack_160._4_4_,1);
  uStack_168 = uVar8;
  FUN_100259ba0(param_1,lStack_128,param_5,uVar11);
  if ((char)param_1[1] != '\0') {
    FUN_100258ff0(*(undefined8 *)(lRam0000000101fddb40 + 0x668));
    uVar9 = getinf(0xc);
    uStack_150 = 4;
    uStack_160 = CONCAT44(uStack_160._4_4_,4);
    uStack_168 = uVar11;
    uStack_158 = uVar8;
    uStack_148 = param_8;
    FUN_100224c30(&UNK_1019b2a60,4,uVar9);
    uVar7 = getinf(10);
    setinf(10,uVar7 & 0x7fffffff);
    uVar9 = getinf(0x13);
    setinf(0x15,uVar9);
    uVar9 = getinf(0x14);
    setinf(0x16,uVar9);
    setinf(0x10,0xffffffffffffffff);
    uVar13 = getinf(0x17);
    if (uVar13 < 0x20) {
      setinf(0x17,0x20);
    }
    FUN_10025bd40();
    cVar5 = getinf_flag(10,2);
    if (cVar5 != '\0') {
      FUN_10025ba10(param_1,uVar11,uVar8);
    }
  }
  FUN_10025ca90(*param_1,lVar2);
  FUN_1001dea50(*param_1,0x5f,lStack_120);
  flush_buffers();
  FUN_10004bce0(7,cVar4);
  *(undefined1 *)(param_1 + 1) = 0;
  *(uint *)(*param_1 + 0x48) = *(uint *)(*param_1 + 0x48) & 0xfffffffe;
  flush_buffers();
code_r0x00010025a9d7:
  FUN_1015efaf0(uStack_58 ^ (ulonglong)auStack_188);
  return;
}

