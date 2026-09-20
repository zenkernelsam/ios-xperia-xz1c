// _auth_chain_a_client_udp_post_decrypt @ 0x10049ffd8
__int64 __fastcall auth_chain_a_client_udp_post_decrypt(__int64 a1, __int64 *a2, int a3)
{
  __int64 v5; // x19
  __int64 v6; // x23
  unsigned int v7; // w22
  unsigned __int64 v8; // x9
  unsigned __int64 v9; // x8
  unsigned __int64 v10; // x8
  __int64 v11; // x20
  size_t v12; // x0
  __int64 v14; // [xsp+8h] [xbp-178h] BYREF
  __int64 v15[4]; // [xsp+10h] [xbp-170h] BYREF
  char __s[16]; // [xsp+30h] [xbp-150h] BYREF
  __int128 v17; // [xsp+40h] [xbp-140h]
  __int128 v18; // [xsp+50h] [xbp-130h]
  __int128 v19; // [xsp+60h] [xbp-120h]
  __int128 v20; // [xsp+70h] [xbp-110h]
  __int128 v21; // [xsp+80h] [xbp-100h]
  __int128 v22; // [xsp+90h] [xbp-F0h]
  __int128 v23; // [xsp+A0h] [xbp-E0h]
  __int128 v24; // [xsp+B0h] [xbp-D0h]
  __int128 v25; // [xsp+C0h] [xbp-C0h]
  __int128 v26; // [xsp+D0h] [xbp-B0h]
  __int128 v27; // [xsp+E0h] [xbp-A0h]
  __int128 v28; // [xsp+F0h] [xbp-90h]
  __int128 v29; // [xsp+100h] [xbp-80h]
  __int128 v30; // [xsp+110h] [xbp-70h]
  __int128 v31; // [xsp+120h] [xbp-60h]
  _BYTE v32[16]; // [xsp+138h] [xbp-48h] BYREF

  if ( a3 < 9 )
    return 0;
  v5 = *a2;
  v6 = *(_QWORD *)(a1 + 72);
  v7 = a3 - 1;
  ss_md5_hmac_with_key((__int64)v32, *a2, a3 - 1, *(_QWORD *)(v6 + 40), *(_DWORD *)(v6 + 52));
  if ( v32[0] != *(unsigned __int8 *)(v5 + v7) )
    return 0;
  ss_md5_hmac_with_key((__int64)v32, v5 + (unsigned int)a3 - 8, 7, *(_QWORD *)(a1 + 40), *(unsigned __int16 *)(a1 + 58));
  shift128plus_init_from_bin(v6 + 104, (__int64)v32, 16);
  v8 = *(_QWORD *)(v6 + 112);
  v9 = *(_QWORD *)(v6 + 104) ^ (*(_QWORD *)(v6 + 104) << 23);
  v10 = (v8 >> 26) ^ (v9 >> 17) ^ v8 ^ v9;
  *(_QWORD *)(v6 + 104) = v8;
  *(_QWORD *)(v6 + 112) = v10;
  v30 = 0u;
  v31 = 0u;
  v28 = 0u;
  v29 = 0u;
  v11 = a3 + 127 * (unsigned int)((v10 + v8) / 0x7F) - ((_DWORD)v10 + (_DWORD)v8) - 8;
  v26 = 0u;
  v27 = 0u;
  v24 = 0u;
  v25 = 0u;
  v22 = 0u;
  v23 = 0u;
  v20 = 0u;
  v21 = 0u;
  v18 = 0u;
  v19 = 0u;
  *(_OWORD *)__s = 0u;
  v17 = 0u;
  base64_encode_common(*(_QWORD *)(v6 + 40), *(unsigned int *)(v6 + 52), __s, 0, 1);
  v12 = strlen(__s);
  base64_encode_common(v32, 16, &__s[v12], 0, 1);
  aca_env_init(v6 + 128, __s);
  aca_crypto_init(v6 + 128, v15, 0);
  aca_crypto_decrypt(v6 + 128, v15, v5, (int)v11, v5, &v14);
  if ( v15[0] )
    sub_100266054(v15[0]);
  return v11;
}
