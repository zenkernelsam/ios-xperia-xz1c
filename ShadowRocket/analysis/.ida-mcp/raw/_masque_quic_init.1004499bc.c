// _masque_quic_init @ 0x1004499bc
__int64 __fastcall masque_quic_init(__int64 a1, __int64 a2)
{
  __int64 v4; // x8
  __int64 v5; // x9
  __int64 v6; // x0
  const char *v7; // x0
  unsigned int v9; // w8
  unsigned int v10; // w10
  unsigned int v11; // w11
  __int64 v12; // x10
  __int64 v13; // x1
  _BYTE v14[8]; // [xsp+28h] [xbp-3F8h] BYREF
  int v15; // [xsp+30h] [xbp-3F0h]
  __int64 v16; // [xsp+38h] [xbp-3E8h]
  __int64 v17; // [xsp+40h] [xbp-3E0h]
  __int64 v18; // [xsp+50h] [xbp-3D0h]
  char v19; // [xsp+90h] [xbp-390h]
  _QWORD v20[3]; // [xsp+108h] [xbp-318h] BYREF
  __int128 v21; // [xsp+120h] [xbp-300h]
  __int64 (__fastcall *v22)(__int64, _QWORD *, __int64 *, __int64, __int64, __int64, __int64, __int64, __int64); // [xsp+130h] [xbp-2F0h]
  __int64 (__fastcall *v23)(__int64, _QWORD *, __int64 *, __int64, unsigned __int64, __int64, __int64, __int64, __int64); // [xsp+138h] [xbp-2E8h]
  __int64 (__fastcall *v24)(__int64, __int64, unsigned int **, unsigned int *); // [xsp+140h] [xbp-2E0h]
  __int64 (__fastcall *v25)(); // [xsp+148h] [xbp-2D8h]
  __int128 v26; // [xsp+150h] [xbp-2D0h]
  __int128 v27; // [xsp+160h] [xbp-2C0h]
  __int128 v28; // [xsp+170h] [xbp-2B0h]
  __int64 v29; // [xsp+180h] [xbp-2A0h]
  __int64 (*v30)(void); // [xsp+188h] [xbp-298h]
  __int128 v31; // [xsp+190h] [xbp-290h]
  __int128 v32; // [xsp+1A0h] [xbp-280h]
  __int128 v33; // [xsp+1B0h] [xbp-270h]
  __int128 v34; // [xsp+1C0h] [xbp-260h]
  __int128 v35; // [xsp+1D0h] [xbp-250h]
  __int128 v36; // [xsp+1E0h] [xbp-240h]
  __int64 (__fastcall *v37)(__int64, __int64 *); // [xsp+1F0h] [xbp-230h]
  void (__fastcall *v38)(__int64, void **); // [xsp+1F8h] [xbp-228h]
  __int128 v39; // [xsp+200h] [xbp-220h]
  __int64 v40; // [xsp+210h] [xbp-210h]
  __int64 (__fastcall *v41)(__int64, __int64); // [xsp+218h] [xbp-208h]
  __int64 v42; // [xsp+220h] [xbp-200h]
  __int64 (__fastcall *v43)(__int64, unsigned int, __int64 *); // [xsp+228h] [xbp-1F8h]
  __int128 v44; // [xsp+230h] [xbp-1F0h]
  __int128 v45; // [xsp+240h] [xbp-1E0h]
  __int128 v46; // [xsp+250h] [xbp-1D0h]
  __int128 v47; // [xsp+260h] [xbp-1C0h]
  __int128 v48; // [xsp+270h] [xbp-1B0h]
  _BYTE v49[192]; // [xsp+280h] [xbp-1A0h] BYREF
  int64x2_t v50; // [xsp+340h] [xbp-E0h]
  __int128 v51; // [xsp+350h] [xbp-D0h]
  int64x2_t v52; // [xsp+360h] [xbp-C0h]
  __int64 v53; // [xsp+370h] [xbp-B0h]
  __int64 v54; // [xsp+398h] [xbp-88h]

  if ( !a1 || !*(_QWORD *)(a1 + 496) )
    return 4294967294LL;
  *(_QWORD *)(a1 + 552) = 16;
  *(_QWORD *)(a1 + 584) = 16;
  if ( (unsigned int)sub_1002E7330(a1 + 560, 16) != 1
    || (unsigned int)sub_1002E7330(a1 + 592, *(_QWORD *)(a1 + 584)) != 1 )
  {
    return 0xFFFFFFFFLL;
  }
  *(_QWORD *)(a1 + 616) = a1 + 208;
  *(_DWORD *)(a1 + 624) = *(_QWORD *)(a1 + 336);
  *(_QWORD *)(a1 + 632) = a1 + 344;
  *(_DWORD *)(a1 + 640) = *(_QWORD *)(a1 + 472);
  v47 = 0u;
  v48 = 0u;
  v45 = 0u;
  v46 = 0u;
  v42 = 0;
  v44 = 0u;
  v40 = 0;
  v39 = 0u;
  v36 = 0u;
  v35 = 0u;
  v34 = 0u;
  v33 = 0u;
  v32 = 0u;
  v31 = 0u;
  v29 = 0;
  v28 = 0u;
  v27 = 0u;
  v26 = 0u;
  v21 = 0u;
  v20[1] = 0;
  v20[0] = ngtcp2_crypto_client_initial_cb;
  v20[2] = j__ngtcp2_crypto_recv_crypto_data_cb;
  v23 = ngtcp2_crypto_decrypt_cb;
  v24 = ngtcp2_crypto_hp_mask_cb;
  v37 = ngtcp2_crypto_delete_crypto_aead_ctx_cb;
  v38 = ngtcp2_crypto_delete_crypto_cipher_ctx_cb;
  v43 = ngtcp2_crypto_version_negotiation_cb;
  v22 = ngtcp2_crypto_encrypt_cb;
  *(_QWORD *)&v21 = sub_100449D04;
  v25 = sub_100449D44;
  *(_QWORD *)&v26 = sub_100449D8C;
  *(_QWORD *)&v28 = ngtcp2_crypto_recv_retry_cb;
  *(_QWORD *)&v27 = sub_100449DB8;
  v41 = ngtcp2_crypto_get_path_challenge_data_cb;
  *(_QWORD *)&v39 = sub_100449DF8;
  v30 = sub_100449EF0;
  *(_QWORD *)&v31 = sub_100449EF4;
  *(_QWORD *)&v32 = ngtcp2_crypto_update_key_cb;
  *(_QWORD *)&v35 = sub_100449F54;
  ngtcp2_settings_default_versioned(4, v14);
  v4 = 1000000LL * *(unsigned int *)(a1 + 84);
  v16 = a2;
  v17 = v4;
  v18 = *(unsigned __int16 *)(a1 + 76);
  v19 = 1;
  v15 = *(_DWORD *)(a1 + 92);
  ngtcp2_transport_params_default_versioned(1, v49);
  v50 = vdupq_n_s64(0x100000u);
  v51 = xmmword_100664A90;
  v52 = vdupq_n_s64(0x64u);
  v5 = *(unsigned __int16 *)(a1 + 76);
  v53 = 1000000LL * *(unsigned int *)(a1 + 80);
  v54 = v5;
  v6 = ngtcp2_conn_client_new_versioned(a1 + 528, a1 + 584, a1 + 552, a1 + 616, 1, 5, v20, 4, v14, 1, v49, 0, a1);
  if ( (_DWORD)v6 )
  {
    if ( *(_BYTE *)(a1 + 128) == 1 )
    {
      if ( *(_QWORD *)(a1 + 136) )
      {
        v7 = (const char *)ngtcp2_strerror(v6);
        masque_log_write(a1, 0, "masque quic: ngtcp2_conn_client_new failed: %s", v7);
      }
    }
    return 4294967291LL;
  }
  else
  {
    ngtcp2_conn_set_tls_native_handle(*(_QWORD *)(a1 + 528), *(_QWORD *)(a1 + 496));
    v9 = *(_DWORD *)(a1 + 88);
    if ( v9 )
    {
      v10 = *(_DWORD *)(a1 + 80);
      v11 = v10 - 1;
      v12 = 500000LL * v10;
      if ( v11 >= v9 )
        v13 = 1000000LL * v9;
      else
        v13 = v12;
      ngtcp2_conn_set_keep_alive_timeout(*(_QWORD *)(a1 + 528), v13);
    }
    return 0;
  }
}
