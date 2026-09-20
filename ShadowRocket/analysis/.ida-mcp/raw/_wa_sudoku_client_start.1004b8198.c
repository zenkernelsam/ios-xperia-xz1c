// _wa_sudoku_client_start @ 0x1004b8198
__int64 __fastcall wa_sudoku_client_start(__int64 a1, __int64 a2)
{
  __int64 v2; // x21
  __int64 v6; // x2
  __int64 v7; // x3
  __int64 v8; // x4
  __int64 v9; // x5
  __int64 v10; // x6
  __int64 v11; // x7
  __int64 v12; // x7
  __int64 v13; // x4
  __int64 v14; // x5
  __int64 v15; // x6
  __int64 v16; // x7
  __int128 v17; // [xsp+0h] [xbp-90h] BYREF
  __int128 v18; // [xsp+10h] [xbp-80h]
  __int128 v19; // [xsp+20h] [xbp-70h] BYREF
  __int128 v20; // [xsp+30h] [xbp-60h]
  _OWORD v21[2]; // [xsp+40h] [xbp-50h] BYREF
  __int64 v22; // [xsp+60h] [xbp-30h] BYREF

  v2 = 0;
  v22 = 0;
  memset(v21, 0, sizeof(v21));
  v19 = 0u;
  v20 = 0u;
  v17 = 0u;
  v18 = 0u;
  if ( a1 && a2 )
  {
    if ( *(_BYTE *)(a1 + 314) || *(_BYTE *)(a1 + 311) )
    {
      return 0;
    }
    else
    {
      if ( (unsigned int)sudoku_buf_alloc(&v19, 72)
        && (unsigned int)wa_sudoku_user_hash_from_key(
                           *(const char **)a1,
                           &v22,
                           v6,
                           v7,
                           v8,
                           v9,
                           v10,
                           v11,
                           v17,
                           *((__int64 *)&v17 + 1),
                           (const void *)v18,
                           *((__int64 *)&v18 + 1))
        && (unsigned int)wa_sudoku_generate_x25519((void *)(a1 + 248), (__int64)v21)
        && (arc4random_buf((void *)(a1 + 280), 0x10u),
            (unsigned int)wa_sudoku_build_client_hello_payload(
                            (__int64 *)&v19,
                            (__int64)&v22,
                            a1 + 280,
                            (__int64)v21,
                            *(_DWORD *)(a1 + 296),
                            *(_DWORD *)(a1 + 304),
                            *(unsigned __int8 *)(a1 + 309),
                            v12,
                            v17))
        && (unsigned int)wa_sudoku_write_kip_message(
                           (__int64)&v17,
                           1,
                           v20,
                           v19,
                           v13,
                           v14,
                           v15,
                           v16,
                           v17,
                           *((__int64 *)&v17 + 1),
                           (void *)v18,
                           *((const void **)&v18 + 1))
        && (unsigned int)sub_1004B8300(a1, v18, v17, a2) )
      {
        v2 = 1;
        *(_BYTE *)(a1 + 311) = 1;
      }
      else
      {
        v2 = 0;
        *(_BYTE *)(a1 + 314) = 1;
      }
      sub_1004B8158(&v17);
      sub_1004B8158(&v19);
      sodium_memzero((__int64)v21, 0x20u);
      sodium_memzero((__int64)&v22, 8u);
    }
  }
  return v2;
}
