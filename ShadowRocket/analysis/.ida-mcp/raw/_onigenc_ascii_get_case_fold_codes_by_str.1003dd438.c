// _onigenc_ascii_get_case_fold_codes_by_str @ 0x1003dd438
__int64 __fastcall onigenc_ascii_get_case_fold_codes_by_str(__int64 a1, unsigned __int8 *a2, __int64 a3, __int64 a4)
{
  int v4; // w8
  int v5; // w8

  v4 = *a2;
  if ( (unsigned int)(v4 - 65) < 0x1A )
  {
    v5 = 32;
LABEL_5:
    *(_QWORD *)a4 = 0x100000001LL;
    *(_DWORD *)(a4 + 8) = v5 + *a2;
    return 1;
  }
  if ( (unsigned int)(v4 - 97) <= 0x19 )
  {
    v5 = -32;
    goto LABEL_5;
  }
  return 0;
}
