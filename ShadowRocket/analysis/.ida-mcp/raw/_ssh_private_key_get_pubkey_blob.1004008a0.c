// _ssh_private_key_get_pubkey_blob @ 0x1004008a0
__int64 __fastcall ssh_private_key_get_pubkey_blob(
        int *a1,
        _DWORD *a2,
        unsigned __int64 *a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9,
        __int128 a10,
        __int128 a11)
{
  __int64 result; // x0
  int v15; // w8
  int v16; // w9
  int v17; // w21
  const char *v18; // x22
  const char *v19; // x0
  bool v20; // zf
  const char *v21; // x21
  size_t v22; // x25
  size_t v23; // x0
  __int64 v24; // x23
  unsigned __int64 v25; // x26
  size_t v26; // x24
  _DWORD *v27; // x20
  _DWORD *v28; // x20
  __int64 v29; // [xsp+8h] [xbp-D8h] BYREF
  _BYTE __src[133]; // [xsp+13h] [xbp-CDh] BYREF

  result = 0xFFFFFFFFLL;
  if ( a1 && a3 )
  {
    v15 = *a1;
    if ( (unsigned int)(*a1 - 1) < 3 )
    {
      if ( v15 == 2 )
        v16 = 715;
      else
        v16 = 716;
      if ( v15 == 1 )
        v17 = 415;
      else
        v17 = v16;
      v18 = ssh_ec_curve_to_name(v17);
      v19 = ssh_ec_curve_identifier(v17);
      if ( v18 )
        v20 = v19 == 0;
      else
        v20 = 1;
      if ( v20 )
        return 0xFFFFFFFFLL;
      v21 = v19;
      v29 = 133;
      if ( (unsigned int)ssh_ecdsa_key_get_public(*((_QWORD **)a1 + 1), (__int64)__src, &v29) )
        return 0xFFFFFFFFLL;
      v22 = strlen(v18);
      v23 = strlen(v21);
      v24 = v29;
      v25 = v22 + v23 + v29 + 12;
      if ( a2 )
      {
        if ( *a3 < v25 )
        {
          result = 0xFFFFFFFFLL;
LABEL_25:
          *a3 = v25;
          return result;
        }
        v26 = v23;
        *a2 = bswap32(v22);
        v27 = a2 + 1;
        memcpy(v27, v18, v22);
        v28 = (_DWORD *)((char *)v27 + v22);
        *v28++ = bswap32(v26);
        memcpy(v28, v21, v26);
        *(_DWORD *)((char *)v28 + v26) = bswap32(v24);
        memcpy((char *)v28 + v26 + 4, __src, v24);
      }
      result = 0;
      goto LABEL_25;
    }
    if ( v15 == 4 )
    {
      return ssh_ed25519_get_pubkey_blob(*((__int64 **)a1 + 1), (__int64)a2, a3, a4, a5, a6, a7, a8, a9, a10, a11);
    }
    else if ( !v15 )
    {
      return ssh_rsa_get_pubkey_blob(
               *((__int64 **)a1 + 1),
               (__int64)a2,
               a3,
               a4,
               a5,
               a6,
               a7,
               a8,
               a9,
               a10,
               *((__int64 *)&a10 + 1),
               a11);
    }
  }
  return result;
}
