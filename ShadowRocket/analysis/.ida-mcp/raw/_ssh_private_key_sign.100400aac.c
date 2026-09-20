// _ssh_private_key_sign @ 0x100400aac
__int64 __fastcall ssh_private_key_sign(
        int *a1,
        const char *a2,
        __int64 a3,
        unsigned __int64 *a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9,
        __int64 a10)
{
  __int64 result; // x0
  int v16; // w8
  unsigned __int64 v17; // x9
  __int64 v18; // x7
  int v19; // w2
  _QWORD *v20; // x23
  int v22; // w0
  unsigned __int64 v23; // x8
  size_t v24; // x21
  bool v25; // cc
  size_t v26; // x8
  bool v27; // cc
  size_t v28; // x8
  unsigned __int64 v29; // x22
  __int64 v30; // x0
  __int64 v31; // x2
  __int64 v32; // [xsp+0h] [xbp-1A0h]
  size_t v33; // [xsp+8h] [xbp-198h] BYREF
  size_t v34; // [xsp+10h] [xbp-190h] BYREF
  char v35[128]; // [xsp+18h] [xbp-188h] BYREF
  _BYTE __src[128]; // [xsp+98h] [xbp-108h] BYREF
  _BYTE v37[64]; // [xsp+118h] [xbp-88h] BYREF

  result = 0xFFFFFFFFLL;
  if ( !a1 || !a4 )
    return result;
  v16 = *a1;
  if ( (unsigned int)(*a1 - 1) >= 3 )
  {
    if ( v16 == 4 )
      return ssh_ed25519_sign(*((_QWORD *)a1 + 1), a3, a4, a5, a6, a6, a7, a8, a9, a10);
    if ( v16 )
      return result;
    v20 = (_QWORD *)*((_QWORD *)a1 + 1);
    if ( !v20 )
      return result;
    if ( !*v20 )
      return 0xFFFFFFFFLL;
    v22 = sub_100275284();
    if ( v22 < 1 )
      return 0xFFFFFFFFLL;
    LODWORD(v23) = v22;
    if ( !a3 )
    {
      result = 0;
      v23 = (unsigned int)v23;
      goto LABEL_34;
    }
    if ( *a4 < (unsigned int)v22 )
    {
      *a4 = (unsigned int)v22;
      return 0xFFFFFFFFLL;
    }
    if ( !a2 )
      goto LABEL_51;
    if ( !strcmp(a2, "rsa-sha2-512") )
    {
      if ( (unsigned int)ssh_sha512(a5, a6, (__int64)__src) )
        return 0xFFFFFFFFLL;
      v30 = 674;
      v31 = 64;
    }
    else
    {
      if ( strcmp(a2, "ssh-rsa") )
      {
LABEL_51:
        if ( (unsigned int)ssh_sha256(a5, a6, (__int64)__src) )
          return 0xFFFFFFFFLL;
        v30 = 672;
        v31 = 32;
        goto LABEL_59;
      }
      if ( (unsigned int)ssh_sha1(a5, a6, (__int64)__src) )
        return 0xFFFFFFFFLL;
      v30 = 64;
      v31 = 20;
    }
LABEL_59:
    *(_DWORD *)v35 = 0;
    if ( (unsigned int)sub_100276B84(v30, __src, v31, a3, v35, *v20) != 1 )
      return 0xFFFFFFFFLL;
    result = 0;
    v23 = *(unsigned int *)v35;
LABEL_34:
    *a4 = v23;
    return result;
  }
  v17 = 160;
  if ( v16 == 2 )
    v17 = 120;
  if ( v16 == 1 )
    v17 = 80;
  if ( !a3 )
  {
    result = 0;
    goto LABEL_24;
  }
  if ( *a4 < v17 )
  {
LABEL_24:
    *a4 = v17;
    return result;
  }
  if ( !a5 )
    return result;
  if ( v16 == 2 )
  {
    if ( !(unsigned int)ssh_sha384(a5, a6, (__int64)v37) )
    {
      v19 = 48;
      goto LABEL_30;
    }
    return 0xFFFFFFFFLL;
  }
  if ( v16 != 1 )
  {
    if ( !(unsigned int)ssh_sha512(a5, a6, (__int64)v37) )
    {
      v19 = 64;
      goto LABEL_30;
    }
    return 0xFFFFFFFFLL;
  }
  if ( (unsigned int)ssh_sha256(a5, a6, (__int64)v37) )
    return 0xFFFFFFFFLL;
  v19 = 32;
LABEL_30:
  v34 = 128;
  if ( (unsigned int)ssh_ecdsa_sign(
                       *((__int64 **)a1 + 1),
                       (__int64)v37,
                       v19,
                       (__int64)__src,
                       &v34,
                       (__int64)v35,
                       &v33,
                       v18,
                       v32,
                       128) )
    return 0xFFFFFFFFLL;
  v24 = v33;
  if ( v34 )
    v25 = __src[0] < 0;
  else
    v25 = 0;
  if ( v25 )
    v26 = v34 + 1;
  else
    v26 = v34;
  if ( v33 )
    v27 = v35[0] < 0;
  else
    v27 = 0;
  v28 = v33 + v26 + 4;
  if ( v27 )
    ++v28;
  v29 = v28 + 4;
  if ( *a4 >= v28 + 4 )
  {
    sub_100400DBC(__src, v34);
    sub_100400DBC(v35, v24);
    result = 0;
  }
  else
  {
    result = 0xFFFFFFFFLL;
  }
  *a4 = v29;
  return result;
}
