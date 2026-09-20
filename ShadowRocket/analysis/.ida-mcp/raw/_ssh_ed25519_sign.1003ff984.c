// _ssh_ed25519_sign @ 0x1003ff984
__int64 __fastcall ssh_ed25519_sign(
        __int64 a1,
        __int64 a2,
        _QWORD *a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9,
        __int64 a10)
{
  __int64 v12; // x20
  __int64 v16; // x0
  __int64 v17; // x21
  __int64 v19; // [xsp+8h] [xbp-48h] BYREF

  if ( !a1 || !*(_QWORD *)a1 )
    return 0xFFFFFFFFLL;
  v12 = 0xFFFFFFFFLL;
  if ( a3 && *(_DWORD *)(a1 + 8) )
  {
    if ( a2 )
    {
      if ( *a3 > 0x3Fu )
      {
        if ( a4 )
        {
          v16 = sub_100267FF8();
          if ( v16 )
          {
            v17 = v16;
            if ( (int)sub_1002688E4(v16, 0, 0, 0, *(_QWORD *)a1) >= 1 )
            {
              v19 = 64;
              if ( (unsigned int)sub_100268F4C(v17, a2, &v19, a4, a5) == 1 && v19 == 64 )
              {
                v12 = 0;
                *a3 = 64;
              }
            }
            sub_100268100(v17);
          }
        }
        return v12;
      }
    }
    else
    {
      v12 = 0;
    }
    *a3 = 64;
  }
  return v12;
}
