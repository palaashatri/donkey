// requested: idcv_num
// resolved: idcv_num @ 100346df0


/* WARNING: Possible PIC construction at 0x000100346e75: Changing call to branch */
/* WARNING: Possible PIC construction at 0x000100346f43: Changing call to branch */
/* WARNING: Removing unreachable block (ram,0x000100346e7a) */
/* WARNING: Removing unreachable block (ram,0x000100346f48) */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int idcv_num(char *param_1)

{
  char cVar1;
  char *pcVar2;
  int iVar3;
  longlong lVar4;
  longlong unaff_GS_OFFSET;
  
                    /* 0x346df0  928  idcv_num */
  if (param_1 == (char *)0x0) {
    iVar3 = 0x5fb;
code_r0x0001003b4090:
    if (iVar3 == -1) {
      return *(int *)(*(longlong *)
                       (*(longlong *)(unaff_GS_OFFSET + 0x58) + (ulonglong)__tls_index * 8) + 0x108)
      ;
    }
    *(int *)(*(longlong *)(*(longlong *)(unaff_GS_OFFSET + 0x58) + (ulonglong)__tls_index * 8) +
            0x108) = iVar3;
    return iVar3;
  }
  do {
    cVar1 = *param_1;
    if (cVar1 == '\x02') {
      return 0;
    }
    if (cVar1 == '\x03') {
code_r0x000100346f4a:
      iVar3 = idcv_long(param_1);
      return iVar3;
    }
    if (cVar1 == '\a') {
      pcVar2 = *(char **)(param_1 + 8);
      if ((pcVar2 != (char *)0x0) && (*pcVar2 != '\0')) {
        iVar3 = _stricmp(pcVar2,&UNK_10199aaec);
        if (iVar3 == 0) {
          func_0x000100049fc0(param_1);
          param_1[8] = '\x01';
          param_1[9] = '\0';
          param_1[10] = '\0';
          param_1[0xb] = '\0';
          param_1[0xc] = '\0';
          param_1[0xd] = '\0';
          param_1[0xe] = '\0';
          param_1[0xf] = '\0';
          return 0;
        }
        iVar3 = _stricmp(pcVar2,&UNK_10199aaf4);
        if (iVar3 == 0) {
          if (*param_1 == '\x05') {
            FUN_1003409b0(*(undefined8 *)(param_1 + 8),param_1);
          }
          else if (*param_1 == '\a') {
            if (*(longlong *)(param_1 + 8) != 0) {
              param_1[0x10] = '\0';
              param_1[0x11] = '\0';
              param_1[0x12] = '\0';
              param_1[0x13] = '\0';
              param_1[0x14] = '\0';
              param_1[0x15] = '\0';
              param_1[0x16] = '\0';
              param_1[0x17] = '\0';
              func_0x0001003afc60();
              param_1[0x18] = '\0';
              param_1[0x19] = '\0';
              param_1[0x1a] = '\0';
              param_1[0x1b] = '\0';
              param_1[0x1c] = '\0';
              param_1[0x1d] = '\0';
              param_1[0x1e] = '\0';
              param_1[0x1f] = '\0';
            }
            *param_1 = '\x02';
            param_1[8] = '\0';
            param_1[9] = '\0';
            param_1[10] = '\0';
            param_1[0xb] = '\0';
            param_1[0xc] = '\0';
            param_1[0xd] = '\0';
            param_1[0xe] = '\0';
            param_1[0xf] = '\0';
            return 0;
          }
          *param_1 = '\x02';
          param_1[8] = '\0';
          param_1[9] = '\0';
          param_1[10] = '\0';
          param_1[0xb] = '\0';
          param_1[0xc] = '\0';
          param_1[0xd] = '\0';
          param_1[0xe] = '\0';
          param_1[0xf] = '\0';
          return 0;
        }
        goto code_r0x000100346f4a;
      }
      iVar3 = 0x50;
      goto code_r0x0001003b4090;
    }
    if (cVar1 == '\t') {
      return 0;
    }
    if (cVar1 != '\n') {
      iVar3 = 0x5fb;
      goto code_r0x0001003b4090;
    }
    lVar4 = deref_idcv(param_1,2);
    if (lVar4 == 0) {
      return *(int *)(*(longlong *)
                       (*(longlong *)(unaff_GS_OFFSET + 0x58) + (ulonglong)__tls_index * 8) + 0x108)
      ;
    }
  } while( true );
}

