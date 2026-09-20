// _ssh_ed25519_get_pubkey_blob @ 0x1003ffb60
__int64 __fastcall ssh_ed25519_get_pubkey_blob(
        __int64 *a1,
        __int64 a2,
        _QWORD *a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9,
        __int128 a10,
        __int128 a11)
{
  __int64 result; // x0
  __int64 v15; // x0
  __int128 v16; // q1
  __int64 v17; // [xsp+0h] [xbp-40h] BYREF
  _OWORD v18[2]; // [xsp+8h] [xbp-38h] BYREF

  result = 0xFFFFFFFFLL;
  if ( a1 && a3 )
  {
    if ( a2 )
    {
      if ( *a3 > 0x32u )
      {
        v15 = *a1;
        if ( !*a1 )
          return 0xFFFFFFFFLL;
        v17 = 32;
        if ( (int)sub_1002CA9B8(v15, v18, &v17) < 1 )
          return 0xFFFFFFFFLL;
        result = 0;
        *(_DWORD *)a2 = 184549376;
        *(_DWORD *)(a2 + 15) = 0x20000000;
        v16 = v18[1];
        *(_OWORD *)(a2 + 19) = v18[0];
        *(_DWORD *)(a2 + 11) = 959526197;
        *(_QWORD *)(a2 + 4) = *(_QWORD *)"ssh-ed25519";
        *(_OWORD *)(a2 + 35) = v16;
      }
    }
    else
    {
      result = 0;
    }
    *a3 = 51;
  }
  return result;
}
