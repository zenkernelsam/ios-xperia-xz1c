// _auth_aes128_sha1_pack_auth_data @ 0x10049cf54
__int64 __fastcall auth_aes128_sha1_pack_auth_data(
        int *a1,
        __int64 a2,
        __int64 a3,
        const void *a4,
        __int64 a5,
        __int64 a6)
{
  __int64 v11; // x0
  __int64 v12; // x8
  size_t v13; // x28
  __int64 v14; // x21
  size_t v15; // x24
  size_t v16; // x25
  char *v17; // x27
  const void *v18; // x1
  unsigned int v19; // w8
  int v20; // w0
  int v21; // w8
  int v22; // w8
  const char *v23; // x24
  int v24; // w8
  int v25; // w9
  int v26; // t1
  size_t v27; // x0
  void *v28; // x21
  size_t v29; // x0
  size_t v30; // x21
  void *v31; // x0
  unsigned __int8 v32; // w24
  char *v33; // x21
  __int64 v34; // x23
  unsigned __int64 v35; // x8
  const char *v36; // x25
  size_t v37; // x0
  int v38; // w0
  void *v39; // x21
  __int64 v40; // x8
  __int64 v41; // x20
  __int64 v43; // [xsp+0h] [xbp-1F0h] BYREF
  __int64 v44; // [xsp+8h] [xbp-1E8h]
  size_t v45; // [xsp+10h] [xbp-1E0h]
  void *v46; // [xsp+18h] [xbp-1D8h]
  const char *v47; // [xsp+20h] [xbp-1D0h]
  void *v48; // [xsp+28h] [xbp-1C8h]
  unsigned int v49; // [xsp+34h] [xbp-1BCh]
  __int64 v50; // [xsp+38h] [xbp-1B8h]
  const void *v51; // [xsp+40h] [xbp-1B0h]
  unsigned int v52; // [xsp+4Ch] [xbp-1A4h]
  __int128 v53; // [xsp+50h] [xbp-1A0h] BYREF
  _DWORD v54[66]; // [xsp+60h] [xbp-190h] BYREF
  __int128 v55; // [xsp+168h] [xbp-88h] BYREF
  _BYTE v56[24]; // [xsp+178h] [xbp-78h] BYREF

  v51 = a4;
  v11 = xorshift128plus();
  v12 = 1023;
  if ( (int)a5 > 400 )
    v12 = 511;
  v44 = v11;
  v13 = v11 & v12;
  v14 = ((unsigned int)v11 & (unsigned int)v12) + 31;
  v50 = a5;
  v49 = v14 + a5;
  v52 = v14 + a5 + 4;
  v47 = *(const char **)(a3 + 32);
  v15 = *(unsigned __int16 *)(a2 + 52);
  v16 = *(unsigned __int16 *)(a2 + 58);
  v17 = (char *)malloc(v16 + v15);
  memcpy(v17, *(const void **)(a2 + 24), v15);
  v18 = *(const void **)(a2 + 40);
  v48 = v17;
  v45 = v15;
  memcpy(&v17[v15], v18, v16);
  v46 = (void *)(a6 + v14);
  arc4random_buf((void *)(a6 + v14 - v13), v13);
  v19 = a1[2] + 1;
  a1[2] = v19;
  if ( v19 >= 0xFF000001 )
  {
    arc4random_buf(a1, 8u);
    arc4random_buf(a1 + 2, 4u);
    a1[2] &= 0xFFFFFFu;
  }
  v20 = time(0);
  v21 = *a1;
  *(_DWORD *)v56 = v20;
  *(_DWORD *)&v56[4] = v21;
  v22 = a1[2];
  *(_DWORD *)&v56[8] = v22;
  *(_WORD *)&v56[12] = v52;
  v56[14] = v44;
  v56[15] = BYTE1(v13);
  if ( !*(_QWORD *)(a3 + 40) )
  {
    v23 = *(const char **)(a2 + 8);
    if ( !v23 )
      goto LABEL_15;
    v24 = *(unsigned __int8 *)v23;
    if ( !*v23 )
      goto LABEL_15;
    if ( (unsigned int)(v24 - 48) > 9 )
    {
      v25 = 0;
    }
    else
    {
      v25 = 0;
      do
      {
        v25 = 10 * v25 + v24 - 48;
        v26 = *(unsigned __int8 *)++v23;
        v24 = v26;
      }
      while ( (unsigned int)(v26 - 48) < 0xA );
    }
    if ( v24 != 58
      || (v27 = *(int *)(a3 + 72),
          *(_DWORD *)(a3 + 48) = v25,
          *(_DWORD *)(a3 + 52) = v27,
          v28 = malloc(v27),
          *(_QWORD *)(a3 + 40) = v28,
          v29 = strlen(v23 + 1),
          (*(void (__fastcall **)(void *, unsigned __int8 *, size_t))(a3 + 64))(v28, (unsigned __int8 *)v23 + 1, v29),
          !*(_QWORD *)(a3 + 40)) )
    {
LABEL_15:
      arc4random_buf((void *)(a3 + 48), 4u);
      v30 = *(unsigned __int16 *)(a2 + 58);
      *(_DWORD *)(a3 + 52) = v30;
      v31 = malloc(v30);
      *(_QWORD *)(a3 + 40) = v31;
      memcpy(v31, *(const void **)(a2 + 40), v30);
    }
  }
  v32 = v16 + v45;
  memset(v54, 0, 256);
  v33 = (char *)&v43 - ((*(unsigned int *)(a3 + 52) + 15LL) & 0x1FFFFFFF0LL);
  v34 = *(unsigned int *)(a3 + 52);
  memcpy(v33, *(const void **)(a3 + 40), (int)v34);
  base64_encode_common(v33, v34, v54, 0, 1);
  v35 = 1431655766LL * (*(_DWORD *)(a3 + 52) + 2);
  LODWORD(v34) = HIDWORD(v35) + (v35 >> 63);
  v36 = v47;
  v37 = strlen(v47);
  memcpy(&v54[(int)v34], v47, v37);
  v38 = strlen(v36);
  bytes_to_key_with_size((__int64)v54, v38 + 4 * (int)v34, &v53, 0x10u);
  ss_aes_128_cbc((__int64)v56, (__int64)&v55, (__int64)&v53);
  *(_OWORD *)&v56[4] = v55;
  *(_DWORD *)v56 = *(_DWORD *)(a3 + 48);
  v39 = v48;
  (*(void (__fastcall **)(_DWORD *, _BYTE *, __int64, void *, _QWORD))(a3 + 56))(v54, v56, 20, v48, v32);
  *(_DWORD *)&v56[20] = v54[0];
  arc4random_buf((void *)a6, 1u);
  (*(void (__fastcall **)(_DWORD *, __int64, __int64, void *, _QWORD))(a3 + 56))(v54, a6, 1, v39, v32);
  *(_DWORD *)(a6 + 1) = v54[0];
  *(_WORD *)(a6 + 5) = v54[1];
  *(_OWORD *)(a6 + 7) = *(_OWORD *)v56;
  *(_QWORD *)(a6 + 23) = *(_QWORD *)&v56[16];
  memcpy(v46, v51, (int)v50);
  (*(void (__fastcall **)(_DWORD *, __int64, _QWORD, _QWORD, _QWORD))(a3 + 56))(
    v54,
    a6,
    v49,
    *(_QWORD *)(a3 + 40),
    *(unsigned int *)(a3 + 52));
  v40 = a6 + (int)v52;
  v41 = v52;
  *(_DWORD *)(v40 - 4) = v54[0];
  free(v39);
  return v41;
}
