// _nghttp2_bufs_reset @ 0x1004534f4
__int64 __fastcall nghttp2_bufs_reset(__int64 result)
{
  _QWORD *v1; // x19
  __int64 v2; // x8
  _QWORD *v3; // x9
  __int64 v4; // x10
  __int64 v5; // x11
  __int64 v6; // x11
  _QWORD *v7; // x20
  __int64 v8; // x21
  _QWORD *v9; // x22

  v1 = (_QWORD *)result;
  v2 = *(_QWORD *)(result + 48);
  v3 = (_QWORD *)result;
  v4 = v2;
  while ( 1 )
  {
    v3 = (_QWORD *)*v3;
    if ( !v3 )
      break;
    v5 = v3[1];
    v3[5] = v5;
    v6 = v5 + *(_QWORD *)(result + 56);
    v3[3] = v6;
    v3[4] = v6;
    if ( !--v4 )
    {
      v7 = (_QWORD *)*v3;
      *v3 = 0;
      if ( v7 )
      {
        do
        {
          v8 = v1[2];
          v9 = (_QWORD *)*v7;
          nghttp2_mem_free(v8, v7[1]);
          v7[1] = 0;
          result = nghttp2_mem_free(v8, v7);
          v7 = v9;
        }
        while ( v9 );
        v2 = v1[6];
      }
      v1[5] = v2;
      break;
    }
  }
  v1[1] = *v1;
  return result;
}
