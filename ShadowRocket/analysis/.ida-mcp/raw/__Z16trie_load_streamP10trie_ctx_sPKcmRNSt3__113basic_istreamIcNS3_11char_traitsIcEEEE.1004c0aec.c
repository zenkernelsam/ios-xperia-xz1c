// __Z16trie_load_streamP10trie_ctx_sPKcmRNSt3__113basic_istreamIcNS3_11char_traitsIcEEEE @ 0x1004c0aec
__int64 __fastcall trie_load_stream(_QWORD *a1, char *__s1, unsigned __int64 a3)
{
  __int64 result; // x0
  _QWORD *v5; // x21
  int v6; // w8
  __int64 v7; // x0
  _QWORD *v8; // x0
  __n128 v9; // q0
  __int64 v10; // x8
  int8x16_t v11; // q1
  int v12; // w0
  __int64 locale_low; // x8
  int v14; // w0
  __int64 v15; // x8
  int v16; // w8
  std::locale::__imp *v17; // x9
  _QWORD *v18; // x0
  __n128 v19; // q0
  __int64 v20; // x8
  int8x16_t v21; // q1
  int v22; // w0
  std::locale::__imp *locale; // x8
  int v24; // w0
  std::locale::__imp *v25; // x8
  std::locale::__imp *v26; // x8
  _QWORD *v27; // x19
  const std::locale::facet *v28; // x0
  __int64 v29; // x20
  std::locale v30; // [xsp+8h] [xbp-28h] BYREF

  result = 0xFFFFFFFFLL;
  if ( !__s1 || a3 < 4 )
    return result;
  v5 = (_QWORD *)*a1;
  v6 = strncmp(__s1, "XDAT", 4u);
  v7 = *v5;
  if ( !v6 )
  {
    if ( v7 )
    {
      (*(void (__fastcall **)(__int64))(*(_QWORD *)v7 + 8LL))(v7);
      *v5 = 0;
    }
    *((_DWORD *)v5 + 8) = 2;
    v18 = operator new(0x168u);
    v18[35] = 0;
    v18[36] = 0;
    v18[34] = &off_100734C48;
    *((_BYTE *)v18 + 296) = 0;
    v18[38] = &off_100734C78;
    v18[39] = &off_100734CA8;
    v18[40] = 0;
    v18[41] = 0;
    *((_BYTE *)v18 + 336) = 0;
    v18[43] = 0;
    v19 = (__n128)xmmword_100560010;
    v20 = 2;
    v21.i64[0] = 0x1010101010101010LL;
    v21.i64[1] = 0x1010101010101010LL;
    *v18 = off_100734C18;
    v18[1] = 0;
    do
    {
      *(__n128 *)&v18[v20] = v19;
      v19 = (__n128)vaddq_s8((int8x16_t)v19, v21);
      v20 += 2;
    }
    while ( v20 != 34 );
    *v5 = v18;
    if ( sub_1004C0E68(v19) )
    {
      v22 = sub_1004C3AD0(*v5, "*MIN_LEN", &v30);
      locale = v30.__locale_;
      if ( !v22 )
        locale = 0;
      a1[3] = locale;
      v24 = sub_1004C3AD0(*v5, "*MAX_LEN", &v30);
      v25 = v30.__locale_;
      if ( !v24 )
        v25 = 0;
      a1[4] = v25;
      v16 = sub_1004C3AD0(*v5, "*SIZE", &v30);
      result = 0;
      v17 = v30.__locale_;
      goto LABEL_24;
    }
LABEL_28:
    v27 = (_QWORD *)sub_1004C377C(&std::cerr, "ERROR: Failed to read a trie file.", 34);
    std::ios_base::getloc((const std::ios_base *)((char *)v27 + *(_QWORD *)(*v27 - 24LL)));
    v28 = std::locale::use_facet(&v30, &std::ctype<char>::id);
    v29 = ((__int64 (__fastcall *)(const std::locale::facet *, __int64))v28->__vftable[2].~facet_0)(v28, 10);
    std::locale::~locale(&v30);
    std::ostream::put(v27, v29);
    std::ostream::flush(v27);
    return 0xFFFFFFFFLL;
  }
  if ( v7 )
  {
    (*(void (__fastcall **)(__int64))(*(_QWORD *)v7 + 8LL))(v7);
    *v5 = 0;
  }
  *((_DWORD *)v5 + 8) = 1;
  v8 = operator new(0x168u);
  v8[35] = 0;
  v8[36] = 0;
  v8[34] = &off_100734C48;
  *((_BYTE *)v8 + 296) = 0;
  v8[38] = &off_100734C78;
  v8[39] = &off_100734CA8;
  v8[40] = 0;
  v8[41] = 0;
  *((_BYTE *)v8 + 336) = 0;
  v8[43] = 0;
  v9 = (__n128)xmmword_100560010;
  v10 = 2;
  v11.i64[0] = 0x1010101010101010LL;
  v11.i64[1] = 0x1010101010101010LL;
  *v8 = off_100734CD8;
  v8[1] = 0;
  do
  {
    *(__n128 *)&v8[v10] = v9;
    v9 = (__n128)vaddq_s8((int8x16_t)v9, v11);
    v10 += 2;
  }
  while ( v10 != 34 );
  *v5 = v8;
  if ( !sub_1004C0E68(v9) )
    goto LABEL_28;
  v12 = sub_1004C3D08(*v5, "*MIN_LEN", &v30);
  locale_low = SLODWORD(v30.__locale_);
  if ( !v12 )
    locale_low = 0;
  a1[3] = locale_low;
  v14 = sub_1004C3D08(*v5, "*MAX_LEN", &v30);
  v15 = SLODWORD(v30.__locale_);
  if ( !v14 )
    v15 = 0;
  a1[4] = v15;
  v16 = sub_1004C3D08(*v5, "*SIZE", &v30);
  result = 0;
  v17 = (std::locale::__imp *)SLODWORD(v30.__locale_);
LABEL_24:
  if ( v16 )
    v26 = v17;
  else
    v26 = 0;
  a1[5] = v26;
  return result;
}
