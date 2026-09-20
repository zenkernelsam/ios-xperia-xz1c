// _nghttp2_bufs_init3 @ 0x100453164
__int64 __fastcall nghttp2_bufs_init3(
        _QWORD *a1,
        unsigned __int64 a2,
        unsigned __int64 a3,
        __int64 a4,
        unsigned __int64 a5,
        __int64 a6)
{
  __int64 v6; // x29
  __int64 v7; // x30
  __int64 result; // x0
  __int64 v16; // x8
  unsigned __int64 v17; // x10
  _QWORD v18[9]; // [xsp+8h] [xbp-48h] BYREF

  if ( a4 - 1 >= a3 || a2 < a5 )
    return 4294966795LL;
  v18[7] = v6;
  v18[8] = v7;
  result = sub_1004531FC(v18, a2, a6);
  if ( !(_DWORD)result )
  {
    v16 = v18[0];
    v17 = *(_QWORD *)(v18[0] + 32LL) + a5;
    *(_QWORD *)(v18[0] + 24LL) += a5;
    *(_QWORD *)(v16 + 32) = v17;
    *a1 = v16;
    a1[1] = v16;
    a1[2] = a6;
    a1[3] = a2;
    a1[4] = a3;
    a1[5] = 1;
    a1[6] = a4;
    a1[7] = a5;
  }
  return result;
}
