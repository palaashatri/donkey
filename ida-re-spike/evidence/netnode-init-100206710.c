{
  "function": {
    "name": "FUN_100206710",
    "address": "100206710"
  },
  "code": "\r\nvoid FUN_100206710(longlong param_1,char param_2)\r\n\r\n{\r\n  longlong *plVar1;\r\n  undefined8 local_res18 [2];\r\n  \r\n  if (param_2 != '\\0') {\r\n    local_res18[0] = 0xffffffffffffffff;\r\n    FUN_100363aa0();\r\n    return;\r\n  }\r\n  plVar1 = (longlong *)FUN_1003637b0(local_res18,param_1,\"$ strict_bitness\",0,0);\r\n  if (*plVar1 == -1) {\r\n    *(undefined8 *)(param_1 + 0x5c0) = *(undefined8 *)(param_1 + 0x5b8);\r\n    *(undefined1 *)(param_1 + 0x5cc) = 0;\r\n    *(undefined4 *)(param_1 + 0x5c8) = 8;\r\n  }\r\n  return;\r\n}\r\n\r\n",
  "truncated": false
}