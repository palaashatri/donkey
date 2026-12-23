{
  "function": {
    "name": "FUN_100107bc0",
    "address": "100107bc0"
  },
  "code": "\r\nvoid FUN_100107bc0(undefined8 *param_1)\r\n\r\n{\r\n  code *pcVar1;\r\n  char cVar2;\r\n  undefined8 local_res8;\r\n  \r\n  if (*(char *)(param_1 + 0xd) == '\\0') {\r\n    *(undefined1 *)(param_1 + 0xd) = 1;\r\n    netnode_check(&local_res8,\"$ srareas\",0,0);\r\n    param_1[6] = local_res8;\r\n    cVar2 = FUN_100363880(*param_1,param_1 + 6);\r\n    if (cVar2 == '\\0') {\r\n      netnode_check(&local_res8,\"$ regs\",0,0);\r\n      param_1[7] = local_res8;\r\n      cVar2 = netnode_check(param_1 + 6,\"$ srareas\",0,1);\r\n      if (cVar2 == '\\0') {\r\n                    /* WARNING: Subroutine does not return */\r\n        FUN_1000524a0(0x53a);\r\n      }\r\n    }\r\n    if (param_1[3] != 0) {\r\n      if (under_debugger != '\\0') {\r\n        pcVar1 = (code *)swi(3);\r\n        (*pcVar1)();\r\n        return;\r\n      }\r\n                    /* WARNING: Subroutine does not return */\r\n      interr(0x496);\r\n    }\r\n    FUN_10010ad60(param_1);\r\n  }\r\n  return;\r\n}\r\n\r\n",
  "truncated": false
}