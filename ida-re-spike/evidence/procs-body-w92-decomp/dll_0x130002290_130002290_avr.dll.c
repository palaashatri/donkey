// requested: 0x130002290
// resolved: FUN_130002290 @ 130002290


/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

void FUN_130002290(longlong param_1,longlong *param_2,longlong param_3)

{
  undefined1 *puVar1;
  char cVar2;
  int iVar3;
  char *pcVar4;
  char *pcVar5;
  bool bVar6;
  undefined1 auStack_138 [32];
  undefined1 *local_118;
  char *local_110;
  char *local_108;
  longlong local_100;
  undefined8 local_f8;
  char *local_f0;
  longlong local_e8;
  undefined8 local_e0;
  undefined1 local_d8 [144];
  ulonglong local_48;
  
  local_48 = DAT_13000b100 ^ (ulonglong)auStack_138;
  cVar2 = is_spec_segm(*(undefined1 *)(param_3 + 0xb8));
  if (cVar2 == '\0') {
    local_f0 = (char *)0x0;
    local_e8 = 0;
    local_e0 = 0;
    local_108 = (char *)0x0;
    local_100 = 0;
    local_f8 = 0;
    get_segm_name(&local_f0,param_3,1);
    get_segm_class(&local_108,param_3);
    pcVar5 = "";
    if (local_e8 != 0) {
      pcVar5 = local_f0;
    }
    puVar1 = *(undefined1 **)(*(longlong *)(param_1 + 0x18) + 0x30);
    bVar6 = local_100 != 0;
    pcVar4 = "";
    if (local_100 != 0) {
      pcVar4 = local_108;
    }
    iVar3 = strcmp(pcVar4,"CODE");
    if (iVar3 != 0) {
      pcVar4 = "";
      if (bVar6) {
        pcVar4 = local_108;
      }
      strcmp(pcVar4,"DATA");
    }
    local_118 = puVar1;
    local_110 = pcVar5;
    FUN_130002480(param_2);
    if (*(longlong *)(param_3 + 0x20) != 0) {
      btoa64(local_d8,0x88,*(longlong *)(param_3 + 0x20),0);
      local_118 = local_d8;
      FUN_130002480(param_2);
    }
    if (local_108 != (char *)0x0) {
      local_100 = 0;
      qfree();
      local_108 = (char *)0x0;
      local_f8 = 0;
    }
    if (local_f0 != (char *)0x0) {
      local_e8 = 0;
      qfree();
    }
  }
  return;
}

