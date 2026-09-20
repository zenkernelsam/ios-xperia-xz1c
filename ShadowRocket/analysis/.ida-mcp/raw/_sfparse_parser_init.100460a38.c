// _sfparse_parser_init @ 0x100460a38
__int64 __fastcall sfparse_parser_init(__int64 result, __int64 a2, __int64 a3)
{
  __int64 v3; // x8
  __int64 v4; // x9

  v3 = a2 + a3;
  if ( a3 )
  {
    v4 = a2;
  }
  else
  {
    v3 = 0;
    v4 = 0;
  }
  *(_QWORD *)result = v4;
  *(_QWORD *)(result + 8) = v3;
  *(_DWORD *)(result + 16) = 0;
  return result;
}
