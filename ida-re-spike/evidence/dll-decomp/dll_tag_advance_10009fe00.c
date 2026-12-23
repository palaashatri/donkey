// requested: tag_advance
// resolved: tag_advance @ 10009fe00


char * tag_advance(char *param_1,int param_2)

{
  char cVar1;
  uint uVar2;
  int iVar3;
  char *pcVar4;
  int iVar5;
  char *pcStackX_8;
  
                    /* 0x9fe00  1760  tag_advance */
  if (param_1 == (char *)0x0) {
    return (char *)0x0;
  }
  iVar5 = 0;
  if (0 < param_2) {
    do {
      pcVar4 = param_1;
      if (param_1 != (char *)0x0) {
        do {
          param_1 = pcVar4;
          cVar1 = *param_1;
          if ((cVar1 < '\x01') || ('\x04' < cVar1)) break;
          if (cVar1 == '\x03') {
            param_1 = param_1 + 1;
            break;
          }
          if (cVar1 == '\x01') {
            if (param_1[1] != '(') goto code_r0x00010009fe77;
            pcVar4 = param_1 + 2;
            uVar2 = 0;
            do {
              if (*pcVar4 == '\0') break;
              pcVar4 = pcVar4 + 1;
              uVar2 = uVar2 + 1;
            } while (uVar2 < 0x10);
          }
          else if ((cVar1 == '\x02') || (cVar1 == '\x03')) {
code_r0x00010009fe77:
            pcVar4 = param_1 + 1;
            if (param_1[1] != '\0') {
              pcVar4 = param_1 + 2;
            }
          }
          else {
            pcVar4 = param_1;
            if (cVar1 == '\x04') {
              pcVar4 = param_1 + 1;
            }
          }
        } while( true );
      }
      if (*param_1 == '\0') {
        return param_1;
      }
      pcStackX_8 = param_1;
      iVar3 = get_utf8_char(&pcStackX_8);
      if (iVar3 == -1) {
        pcStackX_8 = pcStackX_8 + 1;
      }
      iVar5 = iVar5 + 1;
      param_1 = pcStackX_8;
    } while (iVar5 < param_2);
  }
  return param_1;
}

