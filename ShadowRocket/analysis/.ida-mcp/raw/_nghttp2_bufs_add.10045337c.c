// _nghttp2_bufs_add @ 0x10045337c
__int64 __fastcall nghttp2_bufs_add(__int64 a1, __int64 a2, unsigned __int64 a3)
{
  unsigned __int64 v3; // x19
  __int64 v6; // x23
  void *v7; // x0
  unsigned __int64 v8; // x8
  __int64 result; // x0
  unsigned __int64 v10; // x22

  if ( !a3 )
    return 0;
  v3 = a3;
  do
  {
    while ( 1 )
    {
      v6 = *(_QWORD *)(a1 + 8);
      v7 = *(void **)(v6 + 32);
      v8 = *(_QWORD *)(v6 + 16) - (_QWORD)v7;
      if ( v8 )
        break;
      result = sub_100453408(a1);
      if ( (_DWORD)result )
        return result;
    }
    if ( v8 >= v3 )
      v10 = v3;
    else
      v10 = *(_QWORD *)(v6 + 16) - (_QWORD)v7;
    *(_QWORD *)(v6 + 32) = nghttp2_cpymem(v7);
    a2 += v10;
    v3 -= v10;
  }
  while ( v3 );
  return 0;
}
