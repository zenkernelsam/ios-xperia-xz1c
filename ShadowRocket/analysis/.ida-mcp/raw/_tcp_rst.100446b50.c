// _tcp_rst @ 0x100446b50
__int64 __fastcall tcp_rst(__int64 a1, __int64 a2, __int64 a3, __int64 a4, __int64 a5, __int64 a6, __int64 a7)
{
  __int64 result; // x0

  result = sub_100446BB4(a2, a3, a6, a7);
  if ( result )
    return sub_100446C24(a1, result, a4, a5);
  return result;
}
