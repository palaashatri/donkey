// requested: 0x130018920
// resolved: FUN_130018920 @ 130018920


ulonglong FUN_130018920(longlong param_1,undefined8 *param_2,int *param_3,char *param_4)

{
  char *pcVar1;
  undefined8 uVar2;
  ushort uVar3;
  ulonglong in_RAX;
  int iVar4;
  longlong lVar5;
  int iStackX_20;
  
  if ((param_4 != (char *)0x0) && (*param_4 != '\0')) {
    in_RAX = *(ulonglong *)(param_1 + 0x10);
    iVar4 = 0;
    if (0 < *(int *)(in_RAX + 0x40)) {
      lVar5 = 0;
      do {
        pcVar1 = *(char **)(lVar5 + *(longlong *)(in_RAX + 0x38));
        in_RAX = _stricmp(pcVar1,param_4);
        if (((int)in_RAX == 0) ||
           (((*param_4 != '$' && (*pcVar1 == '$')) &&
            (in_RAX = _stricmp(pcVar1 + 1,param_4), (int)in_RAX == 0)))) {
          if (iVar4 != -1) {
            if ((iVar4 < 0x20) || (iVar4 == 0x40)) {
              uVar3 = 0x40;
            }
            else {
              uVar3 = 0x20;
              if (0x3f < iVar4) {
                uVar3 = 0x40;
              }
            }
            iStackX_20 = (uint)uVar3 << 0x10;
            if (param_3 != (int *)0x0) {
              *param_3 = iStackX_20;
            }
            uVar2 = *(undefined8 *)
                     (*(longlong *)(*(longlong *)(param_1 + 0x10) + 0x38) + (longlong)iVar4 * 8);
            *param_2 = uVar2;
            return CONCAT71((int7)((ulonglong)uVar2 >> 8),1);
          }
          break;
        }
        in_RAX = *(ulonglong *)(param_1 + 0x10);
        iVar4 = iVar4 + 1;
        lVar5 = lVar5 + 8;
      } while (iVar4 < *(int *)(in_RAX + 0x40));
    }
  }
  return in_RAX & 0xffffffffffffff00;
}

