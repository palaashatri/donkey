{
  "function": {
    "name": "FUN_100259580",
    "address": "100259580"
  },
  "code": "\r\nundefined8 FUN_100259580(longlong *param_1,undefined8 param_2)\r\n\r\n{\r\n  char cVar1;\r\n  undefined8 uVar2;\r\n  undefined1 *puVar3;\r\n  longlong local_res18 [2];\r\n  \r\n  netnode_check(local_res18,\"$ fileregions\",0,0);\r\n  if (local_res18[0] == -1) {\r\n    return 1;\r\n  }\r\n  param_1[0x12f] = (longlong)FUN_100259de0;\r\n  param_1[0x130] = (longlong)FUN_100259f20;\r\n  if (*(longlong *)(*param_1 + 0x20) == 0) {\r\n    puVar3 = &DAT_10198c24b;\r\n  }\r\n  else {\r\n    puVar3 = *(undefined1 **)(*param_1 + 0x18);\r\n  }\r\n  cVar1 = FUN_10013d520(param_1[0x12e],param_1 + 0x128,puVar3,\"$ fileregions\",0x18);\r\n  if (cVar1 == '\\0') {\r\n    FUN_10013e290();\r\n    uVar2 = FUN_100036570(param_2);\r\n    FUN_10002cc20(uVar2,\"CVT64: could not link to netnode with name \\'%s\\'\",\"$ fileregions\");\r\n    return 0;\r\n  }\r\n  *(undefined1 *)(param_1 + 0x132) = 1;\r\n  FUN_10013b390(param_1 + 0x128);\r\n  return 1;\r\n}\r\n\r\n",
  "truncated": false
}