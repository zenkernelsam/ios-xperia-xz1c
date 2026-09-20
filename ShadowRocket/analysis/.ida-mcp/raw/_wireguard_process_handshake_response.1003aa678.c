// _wireguard_process_handshake_response @ 0x1003aa678
__int64 __fastcall wireguard_process_handshake_response(__int64 a1, __int64 a2)
{
  __int128 v4; // q1
  __int128 v5; // q1
  __int128 v6; // q1
  __int128 v7; // q1
  __int128 v8; // q1
  __int128 v9; // q1
  __int128 v10; // q1
  __int64 v11; // x19
  _BYTE v13[32]; // [xsp+0h] [xbp-130h] BYREF
  _BYTE v14[32]; // [xsp+20h] [xbp-110h] BYREF
  _BYTE v15[32]; // [xsp+40h] [xbp-F0h] BYREF
  _OWORD v16[2]; // [xsp+60h] [xbp-D0h] BYREF
  __int128 v17; // [xsp+80h] [xbp-B0h] BYREF
  __int128 v18; // [xsp+90h] [xbp-A0h]
  __int128 v19; // [xsp+A0h] [xbp-90h] BYREF
  __int128 v20; // [xsp+B0h] [xbp-80h]
  __int128 v21; // [xsp+C0h] [xbp-70h] BYREF
  __int128 v22; // [xsp+D0h] [xbp-60h]
  _BYTE v23[32]; // [xsp+E8h] [xbp-48h] BYREF

  if ( *(_BYTE *)(a1 + 852) != 1 )
    goto LABEL_7;
  if ( *(_BYTE *)(a1 + 853) != 1 )
    goto LABEL_7;
  v4 = *(_OWORD *)(a1 + 944);
  v21 = *(_OWORD *)(a1 + 928);
  v22 = v4;
  v5 = *(_OWORD *)(a1 + 976);
  v19 = *(_OWORD *)(a1 + 960);
  v20 = v5;
  v6 = *(_OWORD *)(a1 + 880);
  v16[0] = *(_OWORD *)(a1 + 864);
  v16[1] = v6;
  sub_1003AA5DC(&v19, &v19, a2 + 12);
  v7 = *(_OWORD *)(a2 + 28);
  v17 = *(_OWORD *)(a2 + 12);
  v18 = v7;
  sub_1003AA53C(&v21, a2 + 12, 32);
  sub_1002B8824(v14, v16, &v17);
  if ( !(unsigned int)sub_1002DC18C(v14, &unk_10060B500, 32) )
    goto LABEL_7;
  sub_1003AA5DC(&v19, &v19, v14);
  sub_1002B8824(v14, a1 + 32, &v17);
  if ( (unsigned int)sub_1002DC18C(v14, &unk_10060B500, 32)
    && (sub_1003AA5DC(&v19, &v19, v14),
        sub_1003AA864(&v19, v13, v23, &v19, a1 + 338),
        sub_1003AA53C(&v21, v13, 32),
        (unsigned int)chacha20poly1305_decrypt(0, a2 + 44, 16, &v21, 32, 0, v23)) )
  {
    v8 = v18;
    *(_OWORD *)(a1 + 896) = v17;
    *(_OWORD *)(a1 + 912) = v8;
    v9 = v22;
    *(_OWORD *)(a1 + 928) = v21;
    *(_OWORD *)(a1 + 944) = v9;
    v10 = v20;
    *(_OWORD *)(a1 + 960) = v19;
    *(_OWORD *)(a1 + 976) = v10;
    *(_DWORD *)(a1 + 860) = *(_DWORD *)(a2 + 4);
    v11 = 1;
  }
  else
  {
LABEL_7:
    v11 = 0;
  }
  sub_1002DC078(v23, 32);
  sub_1002DC078(&v21, 32);
  sub_1002DC078(&v19, 32);
  sub_1002DC078(v16, 32);
  sub_1002DC078(v15, 32);
  sub_1002DC078(v13, 32);
  return v11;
}
