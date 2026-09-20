// _wireguard_process_initiation_message @ 0x1003aa29c
__int64 __fastcall wireguard_process_initiation_message(__int64 a1, __int64 a2)
{
  __int128 v4; // q1
  bool v5; // zf
  bool v6; // zf
  bool v7; // zf
  uint64_t v8; // x0
  unsigned __int64 v9; // x9
  unsigned __int64 v10; // x10
  int v11; // w9
  __int64 v12; // x21
  __int64 v14; // x10
  bool v15; // cf
  char v16; // w10
  __int128 v17; // q1
  __int128 v18; // q1
  __int128 v19; // q0
  _BYTE v20[32]; // [xsp+4h] [xbp-10Ch] BYREF
  unsigned __int64 v21; // [xsp+24h] [xbp-ECh] BYREF
  unsigned int v22; // [xsp+2Ch] [xbp-E4h]
  __int128 v23; // [xsp+30h] [xbp-E0h] BYREF
  __int128 v24; // [xsp+40h] [xbp-D0h]
  _QWORD v25[4]; // [xsp+50h] [xbp-C0h] BYREF
  __int128 v26; // [xsp+70h] [xbp-A0h] BYREF
  __int128 v27; // [xsp+80h] [xbp-90h]
  __int128 v28; // [xsp+90h] [xbp-80h] BYREF
  __int128 v29; // [xsp+A0h] [xbp-70h]
  _BYTE v30[32]; // [xsp+B8h] [xbp-58h] BYREF

  v28 = xmmword_100802F00;
  v29 = xmmword_100802F10;
  v26 = xmmword_100802F20;
  v27 = xmmword_100802F30;
  sub_1003AA53C(&v26, a1, 32);
  sub_1003AA5DC(&v28, &v28, a2 + 8);
  v4 = *(_OWORD *)(a2 + 24);
  v23 = *(_OWORD *)(a2 + 8);
  v24 = v4;
  sub_1003AA53C(&v26, a2 + 8, 32);
  sub_1002B8824(v20, a1 + 32, &v23);
  if ( (unsigned int)sub_1002DC18C(v20, &unk_10060B500, 32)
    && (sub_1003AA1CC(&v28, v30, &v28, v20, 32),
        (unsigned int)chacha20poly1305_decrypt(v25, a2 + 40, 48, &v26, 32, 0, v30))
    && (sub_1003AA53C(&v26, a2 + 40, 48), *(_BYTE *)(a1 + 288) == 1)
    && (*(_QWORD *)(a1 + 306) == v25[0] ? (v5 = *(_QWORD *)(a1 + 314) == v25[1]) : (v5 = 0),
        v5 ? (v6 = *(_QWORD *)(a1 + 322) == v25[2]) : (v6 = 0),
        v6 ? (v7 = *(_QWORD *)(a1 + 330) == v25[3]) : (v7 = 0),
        v7
     && (sub_1003AA1CC(&v28, v30, &v28, a1 + 370, 32),
         (unsigned int)chacha20poly1305_decrypt(&v21, a2 + 88, 28, &v26, 32, 0, v30))) )
  {
    sub_1003AA53C(&v26, a2 + 88, 28);
    v8 = wireguard_sys_now();
    v9 = bswap64(v21);
    v10 = bswap64(*(_QWORD *)(a1 + 840));
    if ( v9 == v10 && (v9 = bswap32(v22), v10 = bswap32(*(_DWORD *)(a1 + 848)), v9 == v10) )
    {
      v11 = 0;
    }
    else if ( v9 < v10 )
    {
      v11 = -1;
    }
    else
    {
      v11 = 1;
    }
    v12 = 0;
    v14 = *(_QWORD *)(a1 + 1104);
    if ( v14 )
      v15 = v8 - v14 >= 0x15;
    else
      v15 = 1;
    v16 = !v15;
    if ( v11 >= 1 && (v16 & 1) == 0 )
    {
      *(_QWORD *)(a1 + 1104) = v8;
      *(_QWORD *)(a1 + 840) = v21;
      *(_DWORD *)(a1 + 848) = v22;
      v17 = v24;
      *(_OWORD *)(a1 + 896) = v23;
      *(_OWORD *)(a1 + 912) = v17;
      v18 = v27;
      *(_OWORD *)(a1 + 928) = v26;
      *(_OWORD *)(a1 + 944) = v18;
      v19 = v29;
      *(_OWORD *)(a1 + 960) = v28;
      *(_OWORD *)(a1 + 976) = v19;
      *(_DWORD *)(a1 + 860) = *(_DWORD *)(a2 + 4);
      v12 = 1;
      *(_WORD *)(a1 + 852) = 1;
    }
  }
  else
  {
    v12 = 0;
  }
  sub_1002DC078(v30, 32);
  sub_1002DC078(&v26, 32);
  sub_1002DC078(&v28, 32);
  sub_1002DC078(v20, 32);
  return v12;
}
