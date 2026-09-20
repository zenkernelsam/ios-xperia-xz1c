// _onigenc_unicode_property_name_to_ctype @ 0x1003f0e3c
__int64 __fastcall onigenc_unicode_property_name_to_ctype(__int64 a1, unsigned __int64 a2, unsigned __int64 a3)
{
  unsigned __int64 v4; // x20
  int v6; // w22
  unsigned int v7; // w0
  _BYTE *v9; // x19
  __int64 v11; // x8
  unsigned int v12; // w9
  __int16 *v13; // x9
  __int64 v14; // x10
  char *v15; // x10
  unsigned __int8 *v16; // x11
  char *v17; // x12
  __int64 v18; // x13
  __int64 v19; // x17
  unsigned int v20; // t1
  int v21; // w15
  int v22; // t1
  int v23; // w16
  bool v24; // zf
  unsigned int *v25; // [xsp+0h] [xbp-90h] BYREF
  _BYTE v26[61]; // [xsp+Bh] [xbp-85h] BYREF

  if ( a2 < a3 )
  {
    v4 = a2;
    v6 = 0;
    while ( 1 )
    {
      v7 = (*(__int64 (__fastcall **)(unsigned __int64, unsigned __int64))(a1 + 32))(v4, a3);
      if ( v7 > 0x7F )
        return 4294967073LL;
      if ( v7 - 32 > 0x3F || ((1LL << ((unsigned __int8)v7 - 32)) & 0x8000000000002001LL) == 0 )
      {
        v26[v6] = v7;
        if ( v6 > 59 )
          return 4294967073LL;
        ++v6;
      }
      v4 += (*(int (__fastcall **)(unsigned __int64))a1)(v4);
      if ( v4 >= a3 )
        goto LABEL_14;
    }
  }
  v6 = 0;
LABEL_14:
  v9 = &v26[v6];
  *v9 = 0;
  if ( qword_100803160 )
  {
    v25 = 0;
    onig_st_lookup_strend(qword_100803160, (__int64)v26, (__int64)&v26[v6], (__int64)&v25);
    if ( v25 )
      return *v25;
  }
  v11 = v6;
  if ( (unsigned __int64)(v6 - 1LL) > 0x2C )
    return 4294967073LL;
  if ( v6 > 4 )
  {
    if ( (unsigned int)(v6 - 6) < 6 )
    {
LABEL_28:
      v6 += word_1006538F0[v26[5]];
      goto LABEL_29;
    }
    if ( (unsigned int)(v6 - 12) < 4 )
    {
LABEL_27:
      v6 += word_1006538F0[v26[11]];
      goto LABEL_28;
    }
    if ( v6 == 5 )
    {
LABEL_29:
      v6 += word_1006538F0[v26[4]];
      goto LABEL_30;
    }
LABEL_26:
    v6 += word_1006538F0[v26[15]];
    goto LABEL_27;
  }
  if ( (unsigned int)(v6 - 3) < 2 )
  {
LABEL_30:
    v6 += word_1006538F0[v26[2]];
    goto LABEL_31;
  }
  if ( v6 == 1 )
    goto LABEL_32;
  if ( v6 != 2 )
    goto LABEL_26;
LABEL_31:
  v6 += word_1006538F0[v26[1]];
LABEL_32:
  v12 = v6 + word_1006538F0[v26[0] + 2] + word_1006538F0[(unsigned __int8)*(v9 - 1)];
  if ( v12 <= 0x1AF4 )
  {
    v13 = (__int16 *)((char *)&unk_10064A4EC + 4 * v12);
    v14 = *v13;
    if ( (v14 & 0x8000000000000000LL) == 0 )
    {
      v15 = &aLana[v14];
      if ( (((unsigned __int8)*v15 ^ v26[0]) & 0xDF) == 0 )
      {
        v16 = v26;
        v17 = v15;
        v18 = v11;
        while ( v18 )
        {
          v20 = *v16++;
          v19 = v20;
          v21 = byte_100653AF4[v20];
          v22 = (unsigned __int8)*v17++;
          v23 = byte_100653AF4[v22];
          --v18;
          if ( v19 )
            v24 = v21 == v23;
          else
            v24 = 0;
          if ( !v24 )
          {
            if ( v21 != v23 )
              return 4294967073LL;
            break;
          }
        }
        if ( !v15[v11] )
          return (unsigned int)v13[1];
      }
    }
  }
  return 4294967073LL;
}
