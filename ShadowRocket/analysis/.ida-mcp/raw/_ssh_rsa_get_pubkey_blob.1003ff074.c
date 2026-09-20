// _ssh_rsa_get_pubkey_blob @ 0x1003ff074
__int64 __fastcall ssh_rsa_get_pubkey_blob(
        __int64 *a1,
        __int64 a2,
        unsigned __int64 *a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9,
        __int64 a10,
        __int64 a11,
        unsigned __int8 a12)
{
  __int64 result; // x0
  __int64 v15; // x8
  size_t v17; // x21
  unsigned __int64 v18; // x8
  int v19; // w0
  unsigned int v20; // w8
  char *v21; // x22
  __int64 v22; // x23
  unsigned __int8 *v23; // x0
  unsigned __int8 *v24; // x21
  char *v25; // x24
  int v26; // w0
  int v27; // w22
  unsigned int v28; // w8
  int v29; // w9
  void *v30; // x23
  __int64 v31; // [xsp+8h] [xbp-258h] BYREF
  __int64 v32; // [xsp+10h] [xbp-250h] BYREF
  _BYTE __src[512]; // [xsp+18h] [xbp-248h] BYREF

  if ( !a1 )
    return 0xFFFFFFFFLL;
  result = 0xFFFFFFFFLL;
  if ( a3 )
  {
    v15 = *a1;
    if ( v15 )
    {
      v31 = 0;
      v32 = 0;
      sub_100276184(v15, &v32, &v31, 0);
      result = 0xFFFFFFFFLL;
      if ( v32 )
      {
        if ( v31 )
        {
          v17 = (unsigned int)sub_10025215C(v32);
          v18 = v17 + (unsigned int)sub_10025215C(v31) + 21;
          if ( a2 )
          {
            if ( *a3 < v18 )
            {
              *a3 = v18;
              return 0xFFFFFFFFLL;
            }
            *(_DWORD *)a2 = 117440512;
            *(_DWORD *)(a2 + 4) = 761820019;
            *(_DWORD *)(a2 + 7) = 1634955821;
            v19 = sub_100252B30(v31, __src);
            v20 = __src[0];
            *(_WORD *)(a2 + 11) = 0;
            *(_BYTE *)(a2 + 13) = (unsigned __int16)(v19 + (v20 >> 7)) >> 8;
            *(_BYTE *)(a2 + 14) = v19 + (v20 >> 7);
            if ( (v20 & 0x80) != 0 )
            {
              v21 = (char *)(a2 + 16);
              *(_BYTE *)(a2 + 15) = 0;
            }
            else
            {
              v21 = (char *)(a2 + 15);
            }
            v22 = v19;
            memcpy(v21, __src, v19);
            v23 = (unsigned __int8 *)malloc(v17);
            if ( !v23 )
              return 0xFFFFFFFFLL;
            v24 = v23;
            v25 = &v21[v22];
            v26 = sub_100252B30(v32, v23);
            v27 = v26;
            v28 = *v24;
            *v25 = 0;
            v29 = v26 + (v28 >> 7);
            v25[1] = BYTE2(v29);
            v25[2] = BYTE1(v29);
            v25[3] = v26 + (v28 >> 7);
            if ( (v28 & 0x80) != 0 )
            {
              v30 = v25 + 5;
              v25[4] = 0;
            }
            else
            {
              v30 = v25 + 4;
            }
            memcpy(v30, v24, v26);
            free(v24);
            result = 0;
            v18 = (unsigned __int64)v30 + v27 - a2;
          }
          else
          {
            result = 0;
          }
          *a3 = v18;
        }
      }
    }
  }
  return result;
}
