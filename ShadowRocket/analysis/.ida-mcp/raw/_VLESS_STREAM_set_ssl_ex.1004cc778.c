// _VLESS_STREAM_set_ssl_ex @ 0x1004cc778
__int64 __fastcall VLESS_STREAM_set_ssl_ex(__int64 a1, __int64 a2, int a3)
{
  __int64 v6; // x23
  __int64 v7; // x0
  __int64 v8; // x22
  __int64 v9; // d0
  __int64 v11; // x0
  __int64 v12; // x22
  __int64 v13; // x0
  __int64 v14; // x0
  __int64 v15; // x23

  if ( !a1 || !a2 )
  {
    if ( !a1 )
      return 0xFFFFFFFFLL;
    goto LABEL_9;
  }
  *(_QWORD *)(a1 + 48) = 0;
  sub_1004CC604(a1);
  sub_1004CC680(a1);
  *(_DWORD *)(a1 + 40) &= 0xFFFF77FF;
  v6 = sub_10035BAC0(a2);
  v7 = sub_10035BAE8(a2);
  if ( v6 )
  {
    v8 = v7;
    if ( v7 )
    {
      if ( (unsigned int)sub_1002A3750(v6) == 1025 && (unsigned int)sub_1002A3750(v8) == 1025 )
        goto LABEL_15;
LABEL_9:
      v9 = 0xFFFFFFFFLL;
LABEL_10:
      *(_QWORD *)(a1 + 48) = v9;
      return 0xFFFFFFFFLL;
    }
  }
  v11 = sub_1002A3C54(v7);
  v12 = sub_1002A2DDC(v11);
  v13 = sub_1002A3C54(v12);
  v14 = sub_1002A2DDC(v13);
  v15 = v14;
  if ( !v12 || !v14 )
  {
    if ( v12 )
      sub_1002A2E90(v12);
    if ( v15 )
      sub_1002A2E90(v15);
    v9 = 4294967294LL;
    goto LABEL_10;
  }
  sub_10035B988(a2, v12, v14);
LABEL_15:
  *(_QWORD *)(a1 + 32) = a2;
  *(_DWORD *)(a1 + 40) = *(_DWORD *)(a1 + 40) & 0xFFFFFF7F | ((a3 == 1) << 7);
  return sub_1004CC6E8(a1);
}
