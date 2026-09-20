// _onigenc_unicode_ctype_code_range @ 0x1003f0dec
__int64 __fastcall onigenc_unicode_ctype_code_range(unsigned int a1, _QWORD *a2)
{
  int v2; // w8
  _QWORD *v3; // x8

  v2 = a1 - 629;
  if ( a1 < 0x275 )
  {
    v3 = &off_10072FE00 + a1;
    goto LABEL_5;
  }
  if ( v2 < dword_100803158 )
  {
    v3 = &qword_100803168[2 * v2 + 1];
LABEL_5:
    *a2 = *v3;
    return 0;
  }
  return 4294967290LL;
}
