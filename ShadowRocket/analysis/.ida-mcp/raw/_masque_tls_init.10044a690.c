// _masque_tls_init @ 0x10044a690
__int64 __fastcall masque_tls_init(__int64 a1)
{
  __int64 v2; // x20
  __int64 v3; // x22
  bool v4; // zf
  __int64 v6; // x0
  __int64 v7; // x21
  __int64 v8; // x0
  __int64 v9; // x0
  __int64 v10; // x0
  __int64 v11; // x0
  __int64 v12; // x21
  __int64 v13; // x22
  __int64 v14; // x0
  __int64 v15; // x20
  __int64 v16; // x0
  __int64 v17; // x1
  __int64 v18; // x0
  __int64 v19; // x1
  __int64 v20; // x0
  __int64 v21; // x23
  __int64 v22; // x0
  __int64 v23; // x0
  int v24; // w21
  __int64 v25; // x0
  __int64 v26; // x0
  __int64 v27; // x0
  __int64 v28; // x20
  __int64 v29; // x0
  __int64 v30; // x0
  __int64 v31; // x21
  __int64 v32; // x0
  __int64 v33; // x20
  __int64 v34; // x0
  __int64 v35; // [xsp+8h] [xbp-38h] BYREF

  if ( !a1 )
    return 4294967294LL;
  v3 = *(_QWORD *)(a1 + 176);
  v2 = *(_QWORD *)(a1 + 184);
  if ( v3 )
    v4 = v2 == 0;
  else
    v4 = 1;
  if ( v4 )
    goto LABEL_7;
  v35 = *(_QWORD *)(a1 + 176);
  v6 = sub_1002CB694(0, &v35, v2);
  v7 = v6;
  if ( !v6 )
  {
    v35 = v3;
    v32 = sub_1002C77C0(0, &v35, v2);
    if ( v32 )
    {
      v33 = v32;
      v34 = sub_1002CA17C();
      if ( v34 )
      {
        v7 = v34;
        if ( (unsigned int)sub_1002CEFD8(v34, v33) == 1 )
          goto LABEL_12;
        sub_10026B530(v33);
        sub_1002CA1D0(v7);
      }
      else
      {
        sub_10026B530(v33);
      }
    }
LABEL_7:
    *(_QWORD *)(a1 + 504) = 0;
    if ( *(_BYTE *)(a1 + 128) == 1 && *(_QWORD *)(a1 + 136) )
      masque_log_write(a1, 0, "masque tls: invalid private key");
    return 4294967292LL;
  }
LABEL_12:
  *(_QWORD *)(a1 + 504) = v7;
  if ( *(_QWORD *)(a1 + 192) )
  {
    if ( *(_QWORD *)(a1 + 200) )
    {
      v35 = *(_QWORD *)(a1 + 192);
      v8 = sub_1002CB8A0(0, &v35);
      *(_QWORD *)(a1 + 512) = v8;
      if ( !v8 )
      {
        if ( *(_BYTE *)(a1 + 128) == 1 && *(_QWORD *)(a1 + 136) )
          masque_log_write(a1, 0, "masque tls: invalid peer public key");
        return 4294967292LL;
      }
    }
  }
  v9 = sub_10037BE50();
  v10 = sub_100359F54(v9);
  *(_QWORD *)(a1 + 488) = v10;
  if ( !v10 )
    return 4294967292LL;
  if ( !*(_DWORD *)a1 && (unsigned int)ngtcp2_crypto_boringssl_configure_client_context() )
  {
    if ( *(_BYTE *)(a1 + 128) == 1 && *(_QWORD *)(a1 + 136) )
      masque_log_write(a1, 0, "masque tls: failed to configure BoringSSL QUIC context");
    return 4294967292LL;
  }
  BYTE2(v35) = 51;
  LOWORD(v35) = 26626;
  if ( (unsigned int)sub_10035E714() )
    return 4294967292LL;
  v11 = sub_1003691C0(*(_QWORD *)(a1 + 488), 1, sub_10044AA1C);
  v12 = *(_QWORD *)(a1 + 488);
  v13 = *(_QWORD *)(a1 + 504);
  v14 = sub_10030A020(v11);
  if ( !v14 )
    goto LABEL_41;
  v15 = v14;
  sub_1003011F8(v14, 2);
  v16 = sub_1002FF874(v15);
  sub_100296AB0(v16, 0);
  v18 = sub_1003013B0(v15, v17);
  sub_1003036D8(v18, 0);
  v20 = sub_1003013C8(v15, v19);
  sub_1003036D8(v20, 86400);
  sub_1003013E0(v15, v13);
  v21 = sub_1002FF85C(v15);
  sub_100306558(v21, "CN", 4097, "masque-client", -1, 0xFFFFFFFFLL, 0);
  v22 = sub_100301310(v15, v21);
  v23 = sub_100268794(v22);
  if ( (int)sub_100307334(v15, v13, v23) < 1 || (unsigned int)sub_100369370(v12, v15) != 1 )
  {
    sub_10030A26C(v15);
    goto LABEL_41;
  }
  v24 = sub_100361E7C(v12, v13);
  sub_10030A26C(v15);
  if ( v24 != 1 )
  {
LABEL_41:
    if ( *(_BYTE *)(a1 + 128) == 1 && *(_QWORD *)(a1 + 136) )
      masque_log_write(a1, 0, "masque tls: failed to install client certificate");
    return 4294967292LL;
  }
  v25 = sub_10035A968(*(_QWORD *)(a1 + 488));
  *(_QWORD *)(a1 + 496) = v25;
  if ( v25 )
  {
    sub_10035E3B4(v25, *(_QWORD *)(a1 + 160));
    v26 = sub_10035B860(*(_QWORD *)(a1 + 496));
    if ( !*(_DWORD *)a1 )
    {
      *(_QWORD *)(a1 + 536) = sub_10044AA24;
      *(_QWORD *)(a1 + 544) = a1;
      sub_10035F014(*(_QWORD *)(a1 + 496), 0, a1 + 536);
      sub_10035CB5C(*(_QWORD *)(a1 + 496), 0, 0);
      return 0;
    }
    v27 = sub_1002A3C54(v26);
    v28 = sub_1002A2DDC(v27);
    v29 = sub_1002A3C54(v28);
    v30 = sub_1002A2DDC(v29);
    v31 = v30;
    if ( v28 && v30 )
    {
      sub_10035B988(*(_QWORD *)(a1 + 496), v28, v30);
      return 0;
    }
    sub_1002A2E90(v28);
    sub_1002A2E90(v31);
  }
  return 4294967292LL;
}
