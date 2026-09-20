// _onigenc_with_ascii_strncmp @ 0x1003dd62c
__int64 __fastcall onigenc_with_ascii_strncmp(
        __int64 a1,
        unsigned __int64 a2,
        unsigned __int64 a3,
        unsigned __int8 *a4,
        int a5)
{
  int v9; // w23
  __int64 result; // x0

  if ( a5 < 1 )
    return 0;
  v9 = a5 + 1;
  while ( a2 < a3 )
  {
    result = *a4 - (*(unsigned int (__fastcall **)(unsigned __int64, unsigned __int64))(a1 + 32))(a2, a3);
    if ( (_DWORD)result )
      return result;
    ++a4;
    a2 += (*(int (__fastcall **)(unsigned __int64))a1)(a2);
    if ( (unsigned int)--v9 <= 1 )
      return 0;
  }
  return *a4;
}
