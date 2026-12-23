// requested: load_ids_module
// resolved: load_ids_module @ 100302b90


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void load_ids_module(longlong param_1)

{
  ushort *puVar1;
  char cVar2;
  int iVar3;
  longlong lVar4;
  undefined8 uVar5;
  longlong lVar6;
  longlong lVar7;
  undefined1 auStack_1e8 [32];
  undefined8 uStack_1c8;
  undefined4 uStack_1c0;
  longlong lStack_1b8;
  longlong lStack_1b0;
  longlong lStack_1a8;
  longlong lStack_1a0;
  undefined8 uStack_198;
  undefined8 uStack_190;
  longlong lStack_188;
  undefined4 uStack_180;
  undefined1 uStack_17c;
  undefined1 uStack_17b;
  undefined1 uStack_17a;
  longlong alStack_178 [3];
  longlong *plStack_160;
  undefined8 uStack_158;
  undefined1 uStack_150;
  undefined2 uStack_14f;
  undefined1 auStack_148 [272];
  ulonglong uStack_38;
  
  lVar6 = lRam0000000101fddb40;
                    /* 0x302b90  1074  load_ids_module */
  uStack_38 = _DAT_101fb7140 ^ (ulonglong)auStack_1e8;
  lVar7 = *(longlong *)(lRam0000000101fddb40 + 0x668);
  if (param_1 == 0) goto code_r0x000100300d9c;
  lVar4 = get_root_filename(auStack_148,0x104);
  if (lVar4 < 1) {
code_r0x000100300c87:
    uVar5 = func_0x0001003b49f0(param_1);
    qstrncpy(auStack_148,uVar5,0x104);
    qsplitfile(auStack_148,0,0);
    uStack_180 = FUN_1002ffca0(lVar7 + 0x738,lVar6,auStack_148);
    uStack_17b = 0;
  }
  else {
    set_file_ext(auStack_148,0x104,auStack_148,&UNK_1019bb71c);
    uVar5 = func_0x0001003b49f0(param_1);
    iVar3 = _stricmp(auStack_148,uVar5);
    if (((iVar3 != 0) || (lStack_1b8 = FUN_1001da070(lVar6,0x5e), lStack_1b8 == 0)) ||
       (cVar2 = func_0x000100363880(lVar6,&lStack_1b8), cVar2 == '\0')) goto code_r0x000100300c87;
    lStack_1b0 = lStack_1b8;
    uStack_1c0 = 0x41;
    uStack_1c8 = 8;
    func_0x0001003639d0(lVar7 + 0x738,lVar6,0xfffffffffffffffe,&lStack_1b0);
    uStack_180 = 0xfffffffe;
    uStack_17b = 1;
  }
  puVar1 = (ushort *)(*(longlong *)(lVar6 + 0x668) + 0x910);
  *puVar1 = *puVar1 | 4;
  lStack_1a8 = 0;
  lStack_1a0 = 0;
  uStack_198 = 0;
  uStack_190 = 0;
  uStack_17a = 0;
  uStack_17c = 1;
  alStack_178[1] = 0;
  alStack_178[2] = 0;
  uStack_158 = 0;
  uStack_14f = 1;
  uStack_150 = 1;
  plStack_160 = &lStack_1a8;
  lStack_188 = lVar6;
  alStack_178[0] = param_1;
  idt_open(alStack_178,FUN_1003000f0);
  func_0x0001003afc60(uStack_158);
  if (lStack_1a8 != 0) {
    lVar7 = lStack_1a8;
    if (lStack_1a0 != 0) {
      lVar4 = 0;
      lVar6 = lStack_1a0;
      do {
        if (*(longlong *)(lVar4 + lVar7) != 0) {
          *(undefined8 *)(lVar4 + 8 + lVar7) = 0;
          func_0x0001003afc60();
          *(undefined8 *)(lVar4 + lVar7) = 0;
          *(undefined8 *)(lVar4 + 0x10 + lVar7) = 0;
          lVar7 = lStack_1a8;
        }
        lVar4 = lVar4 + 0x18;
        lVar6 = lVar6 + -1;
      } while (lVar6 != 0);
    }
    lStack_1a0 = 0;
    func_0x0001003afc60(lVar7);
  }
code_r0x000100300d9c:
  FUN_1015efaf0(uStack_38 ^ (ulonglong)auStack_1e8);
  return;
}

