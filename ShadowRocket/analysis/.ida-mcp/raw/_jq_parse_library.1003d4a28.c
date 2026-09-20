// _jq_parse_library @ 0x1003d4a28
__int64 __fastcall jq_parse_library(__int64 a1, __int64 *a2)
{
  __int64 result; // x0
  __int64 v5; // x3
  __int64 v6; // x4
  __int64 v7; // x5
  __int64 v8; // x6
  __int64 v9; // x7
  char v10; // [xsp+0h] [xbp-10h]

  result = jq_parse(a1, a2);
  if ( !(_DWORD)result )
  {
    if ( (unsigned int)block_has_main((__int64 *)*a2) )
    {
      locfile_locate(
        a1,
        -1,
        "jq: error: library should only have function definitions, not a main expression",
        v5,
        v6,
        v7,
        v8,
        v9,
        v10);
      return 1;
    }
    else
    {
      if ( !(unsigned int)block_has_only_binders_and_imports((__int64 *)*a2, a2[1], 128) )
        sub_100524BA8();
      return 0;
    }
  }
  return result;
}
