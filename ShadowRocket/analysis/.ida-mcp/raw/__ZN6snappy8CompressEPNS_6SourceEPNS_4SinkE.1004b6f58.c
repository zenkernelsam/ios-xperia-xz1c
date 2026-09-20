// __ZN6snappy8CompressEPNS_6SourceEPNS_4SinkE @ 0x1004b6f58
__int64 __fastcall snappy::Compress(__int64 a1, __int64 a2)
{
  unsigned __int64 v4; // x0
  unsigned __int64 v5; // x21
  char *v6; // x8
  __int64 v7; // x22
  snappy::internal *v8; // x0
  size_t v9; // x24
  size_t v10; // x28
  snappy::internal *v11; // x23
  const void *v12; // x1
  size_t v13; // x25
  size_t v14; // x24
  unsigned int v15; // w8
  __int64 v16; // x25
  char *v17; // x27
  size_t v18; // x26
  size_t v19; // x0
  size_t v20; // x23
  size_t __n; // [xsp+8h] [xbp-88h] BYREF
  void *__p; // [xsp+10h] [xbp-80h] BYREF
  void *v24; // [xsp+20h] [xbp-70h]
  void *__dst; // [xsp+28h] [xbp-68h]
  __int64 v26; // [xsp+30h] [xbp-60h]
  char v27; // [xsp+3Bh] [xbp-55h] BYREF
  char v28; // [xsp+3Ch] [xbp-54h] BYREF
  char v29; // [xsp+3Dh] [xbp-53h] BYREF
  char v30; // [xsp+3Eh] [xbp-52h] BYREF
  char v31; // [xsp+3Fh] [xbp-51h] BYREF
  __int64 v32; // [xsp+40h] [xbp-50h] BYREF

  v4 = (*(__int64 (__fastcall **)(__int64))(*(_QWORD *)a1 + 16LL))(a1);
  v5 = v4;
  if ( (unsigned int)v4 > 0x7F )
  {
    if ( (unsigned int)v4 >> 14 )
    {
      if ( (unsigned int)v4 >> 21 )
      {
        v27 = v4 | 0x80;
        v28 = ((unsigned int)v4 >> 7) | 0x80;
        v29 = ((unsigned int)v4 >> 14) | 0x80;
        if ( (unsigned int)v4 >> 28 )
        {
          v30 = ((unsigned int)v4 >> 21) | 0x80;
          v6 = (char *)&v32;
          v31 = (unsigned int)v4 >> 28;
        }
        else
        {
          v6 = &v31;
          v30 = v4 >> 21;
        }
      }
      else
      {
        v27 = v4 | 0x80;
        v28 = ((unsigned int)v4 >> 7) | 0x80;
        v6 = &v30;
        v29 = v4 >> 14;
      }
    }
    else
    {
      v27 = v4 | 0x80;
      v6 = &v29;
      v28 = v4 >> 7;
    }
  }
  else
  {
    v6 = &v28;
    v27 = v4;
  }
  v7 = v6 - &v27;
  (*(void (__fastcall **)(__int64, char *, signed __int64))(*(_QWORD *)a2 + 16LL))(a2, &v27, v6 - &v27);
  snappy::internal::WorkingMemory::WorkingMemory((snappy::internal::WorkingMemory *)&__p, v5);
  for ( ; v5; v5 -= v10 )
  {
    v8 = (snappy::internal *)(*(__int64 (__fastcall **)(__int64, size_t *))(*(_QWORD *)a1 + 24LL))(a1, &__n);
    v9 = __n;
    if ( !__n )
      __assert_rtn("Compress", "snappy.cc", 1018, "fragment_size != 0");
    if ( v5 >= 0x10000 )
      v10 = 0x10000;
    else
      v10 = v5;
    if ( __n >= v10 )
    {
      v14 = v10;
      v11 = v8;
    }
    else
    {
      v11 = (snappy::internal *)__dst;
      memcpy(__dst, v8, __n);
      (*(void (__fastcall **)(__int64, size_t))(*(_QWORD *)a1 + 32LL))(a1, v9);
      do
      {
        v12 = (const void *)(*(__int64 (__fastcall **)(__int64, size_t *))(*(_QWORD *)a1 + 24LL))(a1, &__n);
        if ( v10 - v9 >= __n )
          v13 = __n;
        else
          v13 = v10 - v9;
        memcpy((char *)v11 + v9, v12, v13);
        (*(void (__fastcall **)(__int64, size_t))(*(_QWORD *)a1 + 32LL))(a1, v13);
        v9 += v13;
      }
      while ( v9 < v10 );
      if ( v9 != v10 )
        __assert_rtn("Compress", "snappy.cc", 1039, "bytes_read == num_to_read");
      v14 = 0;
    }
    __n = v10;
    v15 = 2 << (__clz(v10 - 1) ^ 0x1F);
    if ( v5 < 0x100 )
      v15 = 256;
    if ( v5 <= 0x4000 )
      v16 = v15;
    else
      v16 = 0x4000;
    bzero(v24, (unsigned int)(2 * v16));
    v17 = (char *)v24;
    v18 = (*(__int64 (__fastcall **)(__int64, size_t, __int64))(*(_QWORD *)a2 + 24LL))(a2, v10 + v10 / 6 + 32, v26);
    v19 = snappy::internal::CompressFragment(v11, (const char *)__n, v18, v17, (unsigned __int16 *)v16);
    v20 = v19 - v18;
    (*(void (__fastcall **)(__int64, size_t, size_t))(*(_QWORD *)a2 + 16LL))(a2, v18, v19 - v18);
    (*(void (__fastcall **)(__int64, size_t))(*(_QWORD *)a1 + 32LL))(a1, v14);
    v7 += v20;
  }
  operator delete(__p);
  return v7;
}
