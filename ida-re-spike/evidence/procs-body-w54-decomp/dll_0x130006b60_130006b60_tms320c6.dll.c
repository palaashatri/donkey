// requested: 0x130006b60
// resolved: FUN_130006b60 @ 130006b60


void FUN_130006b60(longlong *param_1,longlong param_2)

{
  char cVar1;
  int iVar2;
  char *pcVar3;
  char *pcVar4;
  bool bVar5;
  char *local_38;
  longlong local_30;
  undefined8 local_28;
  
  cVar1 = is_spec_segm(*(undefined1 *)(param_2 + 0xb8));
  if (cVar1 == '\0') {
    local_38 = (char *)0x0;
    local_30 = 0;
    local_28 = 0;
    get_segm_name(&local_38,param_2,0);
    pcVar4 = local_38;
    bVar5 = local_30 != 0;
    pcVar3 = "";
    if (local_30 != 0) {
      pcVar3 = local_38;
    }
    iVar2 = strcmp(pcVar3,".bss");
    if (iVar2 != 0) {
      pcVar3 = "";
      if (bVar5) {
        pcVar3 = pcVar4;
      }
      iVar2 = strcmp(pcVar3,".text");
      if (iVar2 != 0) {
        pcVar3 = "";
        if (bVar5) {
          pcVar3 = pcVar4;
        }
        iVar2 = strcmp(pcVar3,".data");
        if (iVar2 != 0) {
          validate_name(&local_38,6,1);
        }
      }
      FUN_130005b40(param_1);
      pcVar4 = local_38;
    }
    if (pcVar4 != (char *)0x0) {
      local_30 = 0;
      qfree(pcVar4);
    }
  }
  return;
}

