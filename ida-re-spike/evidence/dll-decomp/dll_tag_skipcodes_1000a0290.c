// requested: tag_skipcodes
// resolved: tag_skipcodes @ 1000a0290


char * tag_skipcodes(char *param_1)

{
  char cVar1;
  uint uVar2;
  char *pcVar3;
  
                    /* 0xa0290  1765  tag_skipcodes */
  if (param_1 == (char *)0x0) {
    return (char *)0x0;
  }
code_r0x0001000a0295:
  do {
    pcVar3 = param_1;
    cVar1 = *pcVar3;
    if (cVar1 < '\x01') {
      return pcVar3;
    }
    if ('\x04' < cVar1) {
      return pcVar3;
    }
    if (cVar1 == '\x03') {
      return pcVar3 + 1;
    }
    if (cVar1 != '\x01') {
      if ((cVar1 == '\x02') || (cVar1 == '\x03')) {
code_r0x0001000a02e1:
        param_1 = pcVar3 + 1;
        if (pcVar3[1] != '\0') {
          param_1 = pcVar3 + 2;
        }
      }
      else {
        param_1 = pcVar3;
        if (cVar1 == '\x04') {
          param_1 = pcVar3 + 1;
        }
      }
      goto code_r0x0001000a0295;
    }
    if (pcVar3[1] != '(') goto code_r0x0001000a02e1;
    param_1 = pcVar3 + 2;
    uVar2 = 0;
    do {
      if (*param_1 == '\0') break;
      param_1 = param_1 + 1;
      uVar2 = uVar2 + 1;
    } while (uVar2 < 0x10);
  } while( true );
}

