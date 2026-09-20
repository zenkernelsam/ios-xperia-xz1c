// _masque_quic_send_datagram @ 0x10044a244
__int64 __fastcall masque_quic_send_datagram(__int64 a1, __int64 a2, unsigned __int64 a3, __int64 a4)
{
  __int64 result; // x0
  unsigned __int64 v8; // x8
  unsigned __int64 v10; // x26
  __int64 v11; // x23
  __int64 v12; // x24
  unsigned __int64 v13; // x9
  _QWORD *v14; // x27
  _QWORD *v15; // x28
  __int64 v16; // x8
  __int64 v17; // x0
  const char *v18; // x0
  int v19; // [xsp+2Ch] [xbp-84h] BYREF
  __int64 v20; // [xsp+30h] [xbp-80h] BYREF
  _QWORD v21[4]; // [xsp+38h] [xbp-78h] BYREF

  if ( !a1 || !*(_QWORD *)(a1 + 528) )
    return 4294967294LL;
  result = 4294967294LL;
  if ( a3 )
  {
    if ( a2 )
    {
      v8 = *(_QWORD *)(a1 + 520);
      if ( (v8 & 0x8000000000000000LL) == 0 )
      {
        v10 = v8 >> 2;
        v11 = masque_varint_len(v8 >> 2);
        v12 = masque_varint_len(0);
        result = 4294967294LL;
        if ( v11 )
        {
          if ( v12 && ~v11 - v12 >= a3 )
          {
            v13 = *(unsigned __int16 *)(a1 + 76);
            if ( v12 + v11 + a3 <= v13 )
            {
              v14 = (_QWORD *)(a1 + 1000);
              v15 = (_QWORD *)(a1 + 1008);
              result = masque_reserve_buffer((void **)(a1 + 1000), (size_t *)(a1 + 1008), v12 + v11);
              if ( (_DWORD)result )
                return result;
              if ( masque_varint_encode(*v14, *v15, v10) != v11
                || masque_varint_encode(*v14 + v11, *v15 - v11, 0) != v12 )
              {
                return 4294967294LL;
              }
              v19 = 0;
              v16 = *(_QWORD *)(a1 + 1000);
              v20 = 0;
              v21[0] = v16;
              v21[1] = v12 + v11;
              v21[2] = a2;
              v21[3] = a3;
              v17 = ngtcp2_conn_writev_datagram_versioned(
                      *(_QWORD *)(a1 + 528),
                      a1 + 616,
                      1,
                      &v20,
                      *(_QWORD *)(a1 + 968),
                      *(_QWORD *)(a1 + 976),
                      &v19,
                      0,
                      0,
                      v21,
                      2,
                      a4);
              if ( v17 < 0 )
              {
                if ( v17 == -230 )
                {
                  return 4294967287LL;
                }
                else
                {
                  if ( *(_BYTE *)(a1 + 128) == 1 && *(_QWORD *)(a1 + 136) )
                  {
                    v18 = (const char *)ngtcp2_strerror(v17);
                    masque_log_write(a1, 0, "masque quic: write datagram failed: %s", v18);
                  }
                  return 4294967291LL;
                }
              }
              else if ( v17
                     && ((*(__int64 (__fastcall **)(_QWORD, _QWORD, __int64))(a1 + 104))(
                           *(_QWORD *)(a1 + 96),
                           *(_QWORD *)(a1 + 968),
                           v17)
                       & 0x80000000) != 0 )
              {
                return 0xFFFFFFFFLL;
              }
              else if ( v19 )
              {
                return 0;
              }
              else
              {
                return 4294967287LL;
              }
            }
            else if ( *(_BYTE *)(a1 + 128) == 1 && *(_QWORD *)(a1 + 136) )
            {
              masque_log_write(a1, 1, "masque quic: datagram too large: len=%zu max=%u", v12 + v11 + a3, v13);
              return 4294967294LL;
            }
          }
        }
      }
    }
  }
  return result;
}
