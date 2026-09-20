// _nghttp3_map_each @ 0x1004666a8
__int64 __fastcall nghttp3_map_each(_QWORD *a1, __int64 (__fastcall *a2)(_QWORD, __int64), __int64 a3)
{
  __int64 v6; // x22
  __int64 v7; // x23
  __int64 result; // x0

  if ( !a1[5] )
    return 0;
  v6 = 0;
  v7 = a1[6];
  while ( 1 )
  {
    if ( *(_BYTE *)(a1[2] + v6) )
    {
      result = a2(*(_QWORD *)(a1[1] + 8 * v6), a3);
      if ( (_DWORD)result )
        break;
    }
    if ( (unsigned __int64)++v6 >> v7 )
      return 0;
  }
  return result;
}
