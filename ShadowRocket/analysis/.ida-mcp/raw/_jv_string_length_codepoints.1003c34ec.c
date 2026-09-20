// _jv_string_length_codepoints @ 0x1003c34ec
__int64 __fastcall jv_string_length_codepoints(unsigned __int8 a1, _QWORD *a2)
{
  __int64 v4; // x21
  __int64 v5; // x23
  __int64 v6; // x22
  int v8; // [xsp+Ch] [xbp-34h] BYREF

  if ( (a1 & 0xF) != 5 )
    sub_1005239F4();
  v4 = (__int64)(a2 + 2);
  if ( (a1 & 0x80) != 0 )
    ++*(_DWORD *)a2;
  v5 = v4 + (unsigned int)jv_string_length_bytes(a1, (__int64)a2);
  v8 = 0;
  LODWORD(v6) = -1;
  do
  {
    v4 = jvp_utf8_next(v4, v5, &v8);
    v6 = (unsigned int)(v6 + 1);
  }
  while ( v4 );
  jv_free(a1, a2);
  return v6;
}
