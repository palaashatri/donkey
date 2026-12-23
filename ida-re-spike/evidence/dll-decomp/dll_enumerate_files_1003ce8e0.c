// requested: enumerate_files
// resolved: enumerate_files @ 1003ce8e0


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void enumerate_files(longlong param_1,undefined8 param_2,undefined8 param_3,undefined8 param_4,
                    undefined8 *param_5)

{
  int iVar1;
  longlong lVar2;
  undefined1 auStack_3e8 [32];
  undefined8 uStack_3c8;
  undefined1 auStack_3b8 [4];
  undefined1 auStack_3b4 [580];
  undefined8 uStack_170;
  undefined1 auStack_158 [260];
  undefined1 auStack_54 [12];
  ulonglong uStack_48;
  
                    /* 0x3ce8e0  406  enumerate_files */
  uStack_48 = _DAT_101fb7140 ^ (ulonglong)auStack_3e8;
  uStack_170 = 0xffffffffffffffff;
  uStack_3c8 = 0;
  qmakepath(auStack_158,0x104);
  lVar2 = func_0x0001003b49f0(auStack_158);
  iVar1 = qfindfirst(auStack_158,auStack_3b8,0);
  do {
    if (iVar1 != 0) {
code_r0x0001003ce9bf:
      qfindclose(auStack_3b8);
      FUN_1015efaf0(uStack_48 ^ (ulonglong)auStack_3e8);
      return;
    }
    qustrncpy(lVar2,auStack_3b4,auStack_54 + -lVar2);
    iVar1 = (**(code **)*param_5)(param_5,auStack_158);
    if (iVar1 != 0) {
      if (param_1 != 0) {
        qustrncpy(param_1,auStack_158,param_2);
      }
      goto code_r0x0001003ce9bf;
    }
    iVar1 = func_0x0001003c17a0(auStack_3b8);
  } while( true );
}

