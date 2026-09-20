// _argon2_hash @ 0x10040db68
__int64 __fastcall argon2_hash(
        int a1,
        int a2,
        int a3,
        __int64 a4,
        unsigned __int64 a5,
        __int64 a6,
        unsigned __int64 a7,
        void *a8,
        size_t __size,
        __int64 a10,
        rsize_t a11,
        unsigned int a12)
{
  __int64 v20; // x22
  void *v21; // x0
  void *v22; // x19
  __int64 v23; // x0
  void *v25; // [xsp+0h] [xbp-B0h] BYREF
  int v26; // [xsp+8h] [xbp-A8h]
  __int64 v27; // [xsp+10h] [xbp-A0h]
  int v28; // [xsp+18h] [xbp-98h]
  __int64 v29; // [xsp+20h] [xbp-90h]
  int v30; // [xsp+28h] [xbp-88h]
  __int64 v31; // [xsp+30h] [xbp-80h]
  int v32; // [xsp+38h] [xbp-78h]
  __int64 v33; // [xsp+40h] [xbp-70h]
  int v34; // [xsp+48h] [xbp-68h]
  int v35; // [xsp+4Ch] [xbp-64h]
  int v36; // [xsp+50h] [xbp-60h]
  int v37; // [xsp+54h] [xbp-5Ch]
  int v38; // [xsp+58h] [xbp-58h]
  int v39; // [xsp+5Ch] [xbp-54h]

  if ( a8 )
    randombytes_buf(a8, __size);
  if ( HIDWORD(a5) )
    return 4294967291LL;
  if ( HIDWORD(__size) )
    return 4294967293LL;
  if ( HIDWORD(a7) )
    return 4294967289LL;
  v21 = malloc(__size);
  if ( !v21 )
    return 4294967274LL;
  v22 = v21;
  v25 = v21;
  v26 = __size;
  v27 = a4;
  v28 = a5;
  v29 = a6;
  v30 = a7;
  v31 = 0;
  v32 = 0;
  v33 = 0;
  v34 = 0;
  v35 = a1;
  v36 = a2;
  v37 = a3;
  v38 = a3;
  v39 = 0;
  v23 = argon2_ctx((__int64)&v25, a12);
  if ( (_DWORD)v23 )
  {
    v20 = v23;
    sodium_memzero((__int64)v22, __size);
  }
  else if ( a10 && a11 && (unsigned int)argon2_encode_string(a10, a11, &v25, a12) )
  {
    sodium_memzero((__int64)v22, __size);
    sodium_memzero(a10, a11);
    v20 = 4294967265LL;
  }
  else
  {
    if ( a8 )
      memcpy(a8, v22, __size);
    sodium_memzero((__int64)v22, __size);
    v20 = 0;
  }
  free(v22);
  return v20;
}
