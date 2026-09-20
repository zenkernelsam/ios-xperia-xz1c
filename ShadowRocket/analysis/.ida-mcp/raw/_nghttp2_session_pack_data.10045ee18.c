// _nghttp2_session_pack_data @ 0x10045ee18 size=0x2d0
__int64 __fastcall nghttp2_session_pack_data(
        __int64 a1,
        _QWORD *a2,
        unsigned __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6)
{
  _QWORD *v6; // x26
  __int64 (__fastcall *v13)(__int64, _QWORD, _QWORD, _QWORD, _QWORD, _QWORD, _QWORD); // x8
  int v14; // w0
  int v15; // w8
  unsigned __int64 v16; // x27
  __int64 result; // x0
  unsigned __int64 v18; // x25
  __int64 v20; // x8
  char v21; // w8
  unsigned __int64 v22; // x2
  __int64 v23; // x0
  __int64 v24; // x22
  __int64 v25; // x21
  int v26; // [xsp+Ch] [xbp-54h] BYREF

  v6 = (_QWORD *)a2[1];
  if ( (_QWORD *)*a2 != v6 )
    sub_100525788();
  v13 = *(__int64 (__fastcall **)(__int64, _QWORD, _QWORD, _QWORD, _QWORD, _QWORD, _QWORD))(a1 + 2296);
  if ( v13
    || (v13 = *(__int64 (__fastcall **)(__int64, _QWORD, _QWORD, _QWORD, _QWORD, _QWORD, _QWORD))(a1 + 2288)) != 0 )
  {
    v14 = v13(
            a1,
            *(unsigned __int8 *)(a4 + 12),
            *(unsigned int *)(a6 + 80),
            *(unsigned int *)(a1 + 2636),
            *(unsigned int *)(a6 + 84),
            *(unsigned int *)(a1 + 2676),
            *(_QWORD *)(a1 + 2416));
    v15 = *(_DWORD *)(a6 + 84);
    if ( v14 < v15 )
      v15 = v14;
    if ( v15 >= *(_DWORD *)(a1 + 2636) )
      v15 = *(_DWORD *)(a1 + 2636);
    if ( v15 >= *(_DWORD *)(a1 + 2676) )
      v15 = *(_DWORD *)(a1 + 2676);
    if ( v15 < 1 )
      return 4294966394LL;
    v16 = v15;
    if ( v6[2] - v6[4] < (unsigned __int64)v15 )
    {
      if ( (unsigned int)nghttp2_bufs_realloc(a1 + 456, v15 + 10LL) )
        goto LABEL_16;
      if ( (_QWORD *)(a1 + 456) != a2 )
        sub_1005257B0();
      v6 = (_QWORD *)a2[1];
    }
    a3 = v16;
  }
LABEL_16:
  if ( v6[2] - v6[4] < a3 )
    sub_100525850();
  v26 = 0;
  if ( (unsigned int)(*(_DWORD *)a5 - 1) >= 2 )
    sub_1005257D8();
  result = (*(__int64 (__fastcall **)(__int64, _QWORD, _QWORD, unsigned __int64, int *, __int64, _QWORD))(a5 + 16))(
             a1,
             *(unsigned int *)(a4 + 8),
             v6[3],
             a3,
             &v26,
             a5 + 8,
             *(_QWORD *)(a1 + 2416));
  v18 = result;
  if ( (unsigned __int64)(result + 526) > 0x12 || ((1LL << ((unsigned __int8)result + 14)) & 0x40021) == 0 )
  {
    result = 4294966394LL;
    if ( (v18 & 0x8000000000000000LL) == 0 && a3 >= v18 )
    {
      v20 = v6[3];
      v6[3] = v20 - 9;
      v6[4] = v20 + v18;
      *(_BYTE *)(a4 + 13) = 0;
      v21 = v26;
      if ( (v26 & 1) != 0 )
      {
        *(_BYTE *)(a5 + 25) = 1;
        if ( (v21 & 2) == 0 && (*(_BYTE *)(a5 + 24) & 1) != 0 )
          *(_BYTE *)(a4 + 13) |= 1u;
      }
      if ( (v21 & 4) == 0 )
        goto LABEL_32;
      if ( *(_QWORD *)(a1 + 2312) )
      {
        *(_BYTE *)(a5 + 26) = 1;
LABEL_32:
        *(_QWORD *)a4 = v18;
        *(_QWORD *)(a4 + 16) = 0;
        if ( a3 >= v18 + 256 )
          v22 = v18 + 256;
        else
          v22 = a3;
        result = sub_10045F0E8(a1, a4, v22);
        if ( (int)result >= -900 )
        {
          *(_QWORD *)(a4 + 16) = result - v18;
          nghttp2_frame_pack_frame_hd(v6[3], a4);
          v23 = nghttp2_frame_add_pad(a2, a4, *(_QWORD *)(a4 + 16), *(unsigned __int8 *)(a5 + 26));
          v24 = **(_QWORD **)(a6 + 64);
          *(_QWORD *)(a6 + 72) = v24;
          if ( *(_BYTE *)(a1 + 2739) )
          {
            if ( (*(_BYTE *)(a6 + 120) & 0x7Fu) >= 8 )
              sub_100525828(v23);
            if ( (*(_BYTE *)(a6 + 120) & 0x80) != 0 )
            {
              v25 = a1 + 40LL * (*(_BYTE *)(a6 + 120) & 0x7F);
              if ( nghttp2_pq_size(v25 + 128) != 1 )
              {
                nghttp2_pq_remove(v25 + 128, a6 + 8);
                *(_QWORD *)(a6 + 32) += v24;
                if ( (unsigned int)nghttp2_pq_push(v25 + 128, a6 + 8) )
                  sub_100525800();
              }
            }
          }
          if ( *(_QWORD *)a4 || (~v26 & 3) != 0 )
            return 0;
          else
            return 4294966761LL;
        }
        return result;
      }
      return 4294966394LL;
    }
  }
  return result;
}