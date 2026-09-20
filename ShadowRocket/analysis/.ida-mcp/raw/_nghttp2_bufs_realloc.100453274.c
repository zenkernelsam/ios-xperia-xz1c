// _nghttp2_bufs_realloc @ 0x100453274
__int64 __fastcall nghttp2_bufs_realloc(_QWORD *a1, unsigned __int64 a2)
{
  __int64 v2; // x29
  __int64 v3; // x30
  __int64 result; // x0
  __int64 v7; // x8
  __int64 v8; // x9
  __int64 v9; // x10
  __int64 v10; // x9
  _QWORD v11[5]; // [xsp+8h] [xbp-28h] BYREF

  if ( a1[7] > a2 )
    return 4294966795LL;
  v11[3] = v2;
  v11[4] = v3;
  result = sub_1004531FC(v11, a2, a1[2]);
  if ( !(_DWORD)result )
  {
    nghttp2_bufs_free(a1);
    v7 = v11[0];
    *a1 = v11[0];
    a1[1] = v7;
    v8 = a1[7];
    v9 = *(_QWORD *)(v7 + 24) + v8;
    v10 = *(_QWORD *)(v7 + 32) + v8;
    *(_QWORD *)(v7 + 24) = v9;
    *(_QWORD *)(v7 + 32) = v10;
    a1[3] = a2;
    a1[5] = 1;
    return 0;
  }
  return result;
}
