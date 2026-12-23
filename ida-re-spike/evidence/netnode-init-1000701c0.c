{
  "function": {
    "name": "FUN_1000701c0",
    "address": "1000701c0"
  },
  "code": "\r\n/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */\r\n\r\nvoid FUN_1000701c0(longlong param_1)\r\n\r\n{\r\n  undefined1 auStack_158 [32];\r\n  undefined4 local_138;\r\n  undefined1 local_128 [272];\r\n  ulonglong local_18;\r\n  \r\n  local_18 = DAT_101fb7140 ^ (ulonglong)auStack_158;\r\n  if (*(char *)(param_1 + 0x509) == '\\0') {\r\n    get_root_filename(local_128,0x104);\r\n    FUN_10013d3f0(param_1 + 0x498,local_128,\"$ hidden_ranges\",0x30);\r\n    local_138 = 0x30;\r\n    *(code **)(param_1 + 0x4d0) = FUN_100076010;\r\n    *(code **)(param_1 + 0x4d8) = FUN_10007ac30;\r\n    *(code **)(param_1 + 0x4e0) = FUN_10006c2e0;\r\n    FUN_10013d520(*(undefined8 *)(param_1 + 0x4c8),param_1 + 0x498,local_128,\"$ hidden_ranges\");\r\n    *(undefined1 *)(param_1 + 0x509) = 1;\r\n  }\r\n  return;\r\n}\r\n\r\n",
  "truncated": false
}