// _jv_parse @ 0x1003cd214
__int64 __fastcall jv_parse(char *a1)
{
  int v2; // w1

  v2 = strlen(a1);
  return jv_parse_sized_custom_flags((unsigned __int8 *)a1, v2, 0);
}
