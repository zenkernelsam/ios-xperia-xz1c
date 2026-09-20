// _magicsock_send_disco_ping @ 0x10039ea7c
__int64 __fastcall magicsock_send_disco_ping(__int64 a1, _QWORD *a2, __int64 a3, __int64 a4)
{
  __int64 result; // x0
  __int64 v8; // x22
  __int64 (__fastcall *v9)(_QWORD); // x8
  __int64 v10; // x1
  _BYTE v11[128]; // [xsp+Ch] [xbp-C4h] BYREF
  __int64 v12; // [xsp+8Ch] [xbp-44h] BYREF
  int v13; // [xsp+94h] [xbp-3Ch]

  result = 0;
  if ( a1 )
  {
    if ( a2 )
    {
      if ( a3 )
      {
        result = endpoint_get_peer_by_disco(*(_QWORD *)(a1 + 263824), a2);
        if ( result )
        {
          v8 = result;
          sub_1002E7330(&v12, 12);
          result = disco_format_ping((__int64)v11, 0x80u, &v12, (__int128 *)(a1 + 32), 0);
          if ( result )
          {
            result = sub_10039F3C4(a1, v8, v11, result, a3);
            if ( (_DWORD)result )
            {
              if ( a4 )
              {
                *(_QWORD *)a4 = v12;
                *(_DWORD *)(a4 + 8) = v13;
              }
              ++*(_QWORD *)(a1 + 586192);
              sub_10039F61C(a1, v8, 3, "sent disco ping to", a3);
              v9 = *(__int64 (__fastcall **)(_QWORD))(a1 + 586152);
              if ( v9 )
                v10 = v9(*(_QWORD *)(a1 + 586096));
              else
                v10 = 0;
              endpoint_ping_sent(a3, v10);
              return 1;
            }
          }
        }
      }
    }
  }
  return result;
}
