// requested: get_entry_ordinal
// resolved: get_entry_ordinal @ 1002425f0


/* WARNING: Removing unreachable block (ram,0x000100358f2e) */
/* WARNING: Removing unreachable block (ram,0x000100358f3a) */
/* WARNING: Removing unreachable block (ram,0x000100358f4a) */

undefined4 get_entry_ordinal(int param_1)

{
  int iVar1;
  undefined8 *puVar2;
  undefined4 uVar3;
  ushort *puVar4;
  longlong lVar5;
  
                    /* 0x2425f0  590  get_entry_ordinal */
  iVar1 = (int)(*(longlong **)(lRam0000000101fc2c48 + 0x5a8))[0xeb];
  puVar2 = *(undefined8 **)(**(longlong **)(lRam0000000101fc2c48 + 0x5a8) + 0x5e8);
  if (iVar1 == -1) {
    return 0;
  }
  FUN_100359140(puVar2,iVar1,0x49,param_1 + 1,1);
  puVar4 = (ushort *)FUN_1015f1480(*puVar2,(longlong)puVar2 + 0x2d);
  if ((puVar4 == (ushort *)0x0) || (lVar5 = (longlong)puVar4 + (ulonglong)*puVar4 + 2, lVar5 == 0))
  {
    uVar3 = 0;
  }
  else {
    uVar3 = *(undefined4 *)(lVar5 + 2);
  }
  return uVar3;
}

