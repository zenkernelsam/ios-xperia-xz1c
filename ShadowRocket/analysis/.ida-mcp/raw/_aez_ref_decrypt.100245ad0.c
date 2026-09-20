// _aez_ref_decrypt @ 0x100245ad0
__int64 __fastcall aez_ref_decrypt(
        __int64 a1,
        __int64 a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        unsigned int a8,
        unsigned __int8 *a9,
        unsigned int a10,
        void *__dst)
{
  __int64 v11; // x20
  unsigned __int8 *v15; // x21
  unsigned __int8 *v16; // x19
  int v17; // w8
  unsigned __int8 *v18; // x9
  int v19; // w10
  int v20; // t1
  int v21; // t1
  int v22; // w8
  __int64 v23; // x9
  unsigned int v24; // w10
  _BYTE v26[16]; // [xsp+8h] [xbp-58h] BYREF

  v11 = a10;
  if ( a10 >= a8 )
  {
    v15 = a9;
    sub_100245C4C(a1, a2, a3, a4, a5, a6, a7, 8 * a8, v26);
    v16 = (unsigned __int8 *)malloc(a10);
    if ( a10 == a8 )
    {
      sub_100245E88(a1, a2, v26, a10, v16);
      if ( a10 )
      {
        v17 = 0;
        v18 = v16;
        do
        {
          v20 = *v18++;
          v19 = v20;
          v21 = *v15++;
          v17 |= v21 ^ v19;
          --v11;
        }
        while ( v11 );
        if ( v17 )
          v11 = 0xFFFFFFFFLL;
        else
          v11 = 0;
      }
      goto LABEL_21;
    }
    if ( a10 )
    {
      if ( a10 > 0x1F )
      {
        sub_100246990(a1, a2, v26, a9, a10, 1, v16);
        if ( !a8 )
          goto LABEL_20;
        goto LABEL_16;
      }
      sub_100246524(a1, a2, v26, a9, a10, 1, v16);
    }
    if ( !a8 )
      goto LABEL_20;
LABEL_16:
    v22 = 0;
    v23 = a8;
    v24 = a10 - a8;
    do
    {
      v22 |= v16[v24++];
      --v23;
    }
    while ( v23 );
    if ( v22 )
    {
      v11 = 0xFFFFFFFFLL;
LABEL_21:
      free(v16);
      return v11;
    }
LABEL_20:
    memcpy(__dst, v16, a10 - a8);
    v11 = 0;
    goto LABEL_21;
  }
  return 0xFFFFFFFFLL;
}
