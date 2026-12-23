// requested: tag_skipcode
// resolved: tag_skipcode @ 1000a0240


char * tag_skipcode(char *param_1)

{
  char cVar1;
  uint uVar2;
  
                    /* 0xa0240  1764  tag_skipcode */
  if (param_1 == (char *)0x0) {
    return (char *)0x0;
  }
  cVar1 = *param_1;
  if (cVar1 == '\x01') {
    if (param_1[1] == '(') {
      param_1 = param_1 + 2;
      uVar2 = 0;
      do {
        if (*param_1 == '\0') {
          return param_1;
        }
        param_1 = param_1 + 1;
        uVar2 = uVar2 + 1;
      } while (uVar2 < 0x10);
      return param_1;
    }
  }
  else if ((cVar1 != '\x02') && (cVar1 != '\x03')) {
    if (cVar1 != '\x04') {
      return param_1;
    }
    goto code_r0x0001000a025c;
  }
  if (param_1[1] != '\0') {
    return param_1 + 2;
  }
code_r0x0001000a025c:
  return param_1 + 1;
}

