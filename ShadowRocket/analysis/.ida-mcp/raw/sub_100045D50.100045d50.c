// sub_100045D50 @ 0x100045d50
__int64 __fastcall sub_100045D50(void *a1, __int64 a2)
{
  void *v3; // x19
  void *v4; // x22
  NSScanner *v5; // x21
  __int64 v6; // x22
  void *v7; // x22
  int v8; // w23
  char v9; // w9
  unsigned int v10; // w11
  unsigned int v11; // w10
  unsigned int v12; // w8
  unsigned __int64 v13; // x14
  unsigned int v14; // w10
  _DWORD *v15; // x12
  unsigned __int64 v16; // x13
  unsigned int v17; // w15
  unsigned int v18; // w16
  unsigned int v21; // [xsp+4h] [xbp-3Ch] BYREF
  unsigned __int64 v22; // [xsp+8h] [xbp-38h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "componentsSeparatedByString:", CFSTR("/")));
  if ( objc_msgSend(v3, "count") != (void *)2 )
  {
    v6 = 0;
    goto LABEL_21;
  }
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectAtIndexedSubscript:", 1));
  v5 = objc_retainAutoreleasedReturnValue(+[NSScanner scannerWithString:](&OBJC_CLASS___NSScanner, "scannerWithString:", v4));
  objc_release(v4);
  v22 = 0;
  if ( !-[NSScanner scanInteger:](v5, "scanInteger:", &v22) )
    goto LABEL_18;
  v6 = 0;
  if ( !-[NSScanner isAtEnd](v5, "isAtEnd") || v22 > 0x10 )
    goto LABEL_19;
  v21 = 0;
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectAtIndexedSubscript:", 0));
  v8 = inet_pton(2, (const char *)objc_msgSend(objc_retainAutorelease(v7), "UTF8String"), &v21);
  objc_release(v7);
  if ( v8 != 1 )
    goto LABEL_18;
  v9 = v22;
  v10 = v22 ? -1 << -(char)v22 : 0;
  v11 = bswap32(v21);
  v12 = v10 & v11;
  if ( !((v10 & v11) >> 24) )
    goto LABEL_18;
  v13 = 0;
  v14 = v11 | ~v10;
  v15 = &unk_10055F09C;
  do
  {
    v16 = v13;
    if ( v13 == 6 )
      break;
    v17 = *(v15 - 1);
    v18 = v17 | ~*v15;
    v15 += 2;
    ++v13;
  }
  while ( v14 < v17 || v18 < v12 );
  if ( v16 >= 6 )
  {
    *(_DWORD *)(a2 + 32) = 0;
    *(_OWORD *)a2 = 0u;
    *(_OWORD *)(a2 + 16) = 0u;
    *(_BYTE *)(a2 + 32) = v9;
    *(_DWORD *)a2 = bswap32(v12);
    *(_DWORD *)(a2 + 4) = bswap32(v10);
    *(int8x16_t *)(a2 + 8) = vrev32q_s8((int8x16_t)vaddq_s32(vdupq_n_s32(v12), (int32x4_t)xmmword_10055F080));
    *(_DWORD *)(a2 + 24) = v12 + 5;
    *(_DWORD *)(a2 + 28) = v14 - 1;
    v6 = 1;
  }
  else
  {
LABEL_18:
    v6 = 0;
  }
LABEL_19:
  objc_release(v5);
LABEL_21:
  objc_release(v3);
  return v6;
}
