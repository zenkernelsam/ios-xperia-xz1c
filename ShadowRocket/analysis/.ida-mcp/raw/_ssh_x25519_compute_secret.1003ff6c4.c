// _ssh_x25519_compute_secret @ 0x1003ff6c4
__int64 __fastcall ssh_x25519_compute_secret(
        _QWORD *a1,
        __int64 a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9,
        __int64 a10)
{
  __int64 result; // x0
  __int64 v13; // x0
  __int64 v14; // x19
  __int64 v15; // x0
  __int64 v16; // x21
  int v18; // w20
  __int64 v19; // [xsp+8h] [xbp-28h] BYREF

  if ( !a1 )
    return 0xFFFFFFFFLL;
  result = 0xFFFFFFFFLL;
  if ( a3 && a2 && *a1 )
  {
    v13 = sub_1002CA914(948, 0, a2, 32);
    if ( v13 )
    {
      v14 = v13;
      v15 = sub_1002CBF48(*a1, 0);
      if ( v15 )
      {
        v16 = v15;
        if ( (int)sub_1002CCA9C() > 0 && (int)sub_1002CCB28(v16, v14) > 0 )
        {
          v19 = 32;
          v18 = (int)sub_1002CCE6C(v16, a3, &v19) < 1 || v19 != 32;
          sub_1002CC308(v16);
          sub_1002CA1D0(v14);
          return (unsigned int)(v18 << 31 >> 31);
        }
        sub_1002CC308(v16);
      }
      sub_1002CA1D0(v14);
    }
    return 0xFFFFFFFFLL;
  }
  return result;
}
