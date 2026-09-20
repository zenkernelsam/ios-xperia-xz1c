// _ZSTD_compress @ 0x1004db07c
unsigned __int64 __fastcall ZSTD_compress(__int64 a1, __int64 a2, int a3, size_t a4, __int64 a5)
{
  unsigned __int64 v10; // x19
  int v12[4]; // [xsp+8h] [xbp-14D8h] BYREF
  __int128 v13; // [xsp+18h] [xbp-14C8h]
  __int128 v14; // [xsp+28h] [xbp-14B8h]
  __int128 v15; // [xsp+38h] [xbp-14A8h]
  __int128 v16; // [xsp+48h] [xbp-1498h]
  __int128 v17; // [xsp+58h] [xbp-1488h]
  __int128 v18; // [xsp+68h] [xbp-1478h]
  __int128 v19; // [xsp+78h] [xbp-1468h]
  __int128 v20; // [xsp+88h] [xbp-1458h]
  __int128 v21; // [xsp+98h] [xbp-1448h]
  __int128 v22; // [xsp+A8h] [xbp-1438h]
  __int128 v23; // [xsp+B8h] [xbp-1428h]
  __int128 v24; // [xsp+C8h] [xbp-1418h]
  __int128 v25; // [xsp+D8h] [xbp-1408h]
  __int128 v26; // [xsp+E8h] [xbp-13F8h]

  bzero(v12, 0x14A0u);
  sub_1004D93D0(v12);
  v26 = 0u;
  v25 = 0u;
  v24 = 0u;
  v23 = 0u;
  v22 = 0u;
  v21 = 0u;
  v20 = 0u;
  v19 = 0u;
  v18 = 0u;
  v17 = 0u;
  v15 = 0u;
  v16 = 0u;
  v14 = 0u;
  v13 = 0u;
  HIDWORD(v15) = 3;
  LODWORD(v15) = 1;
  v10 = ZSTD_compress_usingDict(v12, a1, a2, a3, a4, 0, 0, a5);
  sub_1004D928C(v12);
  return v10;
}
