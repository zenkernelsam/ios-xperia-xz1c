// _masque_h3_write_streams @ 0x100449590
__int64 __fastcall masque_h3_write_streams(__int64 result, __int64 a2)
{
  __int64 v2; // x19
  __int64 v4; // x8
  __int64 v5; // x9
  _QWORD *v6; // x11
  __int64 v7; // x10
  __int64 v8; // x0
  __int64 v9; // x21
  const char *v10; // x0
  const char *v11; // x0
  __int64 v12; // [xsp+28h] [xbp-268h] BYREF
  int v13; // [xsp+34h] [xbp-25Ch] BYREF
  __int64 v14; // [xsp+38h] [xbp-258h] BYREF
  __int64 v15; // [xsp+40h] [xbp-250h] BYREF
  _BYTE v16[256]; // [xsp+48h] [xbp-248h] BYREF
  _BYTE v17[256]; // [xsp+148h] [xbp-148h] BYREF

  if ( result )
  {
    v2 = result;
    result = *(_QWORD *)(result + 656);
    if ( result )
    {
      if ( *(_QWORD *)(v2 + 528) )
      {
        v14 = -1;
        v15 = 0;
        v13 = 0;
        result = nghttp3_conn_writev_stream(result, &v14, &v13, v17, 16);
        if ( result )
        {
          while ( (result & 0x8000000000000000LL) == 0 )
          {
            v4 = 0;
            v5 = result;
            do
            {
              v6 = &v16[v4];
              v7 = *(_QWORD *)&v17[v4 + 8];
              *v6 = *(_QWORD *)&v17[v4];
              v6[1] = v7;
              v4 += 16;
              --v5;
            }
            while ( v5 );
            v12 = 0;
            v8 = ngtcp2_conn_writev_stream_versioned(
                   *(_QWORD *)(v2 + 528),
                   v2 + 616,
                   1,
                   &v15,
                   *(_QWORD *)(v2 + 968),
                   *(_QWORD *)(v2 + 976),
                   &v12,
                   2 * (unsigned int)(v13 != 0),
                   v14,
                   v16,
                   result,
                   a2);
            v9 = v8;
            if ( v8 < 0 )
            {
              if ( v8 != -230 )
              {
                if ( *(_BYTE *)(v2 + 128) == 1 )
                {
                  if ( *(_QWORD *)(v2 + 136) )
                  {
                    v11 = (const char *)ngtcp2_strerror(v8);
                    masque_log_write(v2, 0, "masque h3: quic writev stream failed: %s", v11);
                  }
                }
                return 4294967291LL;
              }
              result = sub_1004497A8(v2, v14, v12);
              if ( (_DWORD)result )
                return result;
            }
            else
            {
              result = sub_1004497A8(v2, v14, v12);
              if ( (_DWORD)result )
                return result;
              if ( v9 )
              {
                if ( ((*(__int64 (__fastcall **)(_QWORD, _QWORD, __int64))(v2 + 104))(
                        *(_QWORD *)(v2 + 96),
                        *(_QWORD *)(v2 + 968),
                        v9)
                    & 0x80000000) != 0 )
                  return 0xFFFFFFFFLL;
                v15 = 0;
              }
            }
            v14 = -1;
            v13 = 0;
            result = nghttp3_conn_writev_stream(*(_QWORD *)(v2 + 656), &v14, &v13, v17, 16);
            if ( !result )
              return result;
          }
          if ( *(_BYTE *)(v2 + 128) == 1 && *(_QWORD *)(v2 + 136) )
          {
            v10 = (const char *)nghttp3_strerror(result);
            masque_log_write(v2, 0, "masque h3: writev stream failed: %s", v10);
          }
          return 4294967290LL;
        }
      }
      else
      {
        return 0;
      }
    }
  }
  return result;
}
