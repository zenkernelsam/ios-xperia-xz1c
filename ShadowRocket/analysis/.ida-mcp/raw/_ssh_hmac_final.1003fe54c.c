// _ssh_hmac_final @ 0x1003fe54c
void __fastcall ssh_hmac_final(
        _DWORD *a1,
        __int64 a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        int a9,
        int a10)
{
  _BYTE v12[20]; // [xsp+4h] [xbp-2Ch] BYREF

  if ( a1 )
  {
    if ( a1[2] )
    {
      sub_100391F20(v12, a1 + 3);
      sub_10038DDE8(a1 + 3);
      sub_100391C04(a1 + 3, a1 + 27, 64);
      sub_100391C04(a1 + 3, v12, 20);
      sub_100391F20(a2, a1 + 3);
    }
    else if ( *(_QWORD *)a1 )
    {
      sub_100271984();
      sub_100271B24(*(_QWORD *)a1);
    }
    free(a1);
  }
}
