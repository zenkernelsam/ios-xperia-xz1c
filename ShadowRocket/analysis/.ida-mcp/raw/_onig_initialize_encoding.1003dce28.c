// _onig_initialize_encoding @ 0x1003dce28
__int64 __fastcall onig_initialize_encoding(__int64 a1)
{
  __int64 v1; // x19
  __int64 v2; // x10
  __int64 (__fastcall ***v3)(); // x11
  __int64 result; // x0
  __int64 (__fastcall *v5)(__int64); // x8
  __int64 v6; // x9
  _DWORD *v7; // x10

  v1 = a1;
  if ( (__int64 (__fastcall **)())a1 != &OnigEncodingASCII && (*(_BYTE *)(a1 + 144) & 1) != 0 && off_1007E9EB0 )
  {
    v2 = (unsigned int)dword_100802FCC;
    if ( dword_100802FCC < 1 )
      goto LABEL_10;
    v3 = (__int64 (__fastcall ***)())&unk_100802FD8;
    while ( *(v3 - 1) != &OnigEncodingASCII )
    {
      v3 += 2;
      if ( !--v2 )
        goto LABEL_10;
    }
    if ( !*(_DWORD *)v3 )
    {
LABEL_10:
      result = off_1007E9EB0();
      if ( (_DWORD)result )
        return result;
      a1 = sub_1003DCF0C(&OnigEncodingASCII);
    }
  }
  v5 = *(__int64 (__fastcall **)(__int64))(v1 + 120);
  if ( v5 )
  {
    v6 = (unsigned int)dword_100802FCC;
    if ( dword_100802FCC < 1 )
      goto LABEL_19;
    v7 = &unk_100802FD8;
    while ( *((_QWORD *)v7 - 1) != v1 )
    {
      v7 += 4;
      if ( !--v6 )
        goto LABEL_19;
    }
    if ( !*v7 )
    {
LABEL_19:
      result = v5(a1);
      if ( (_DWORD)result )
        return result;
      sub_1003DCF0C(v1);
    }
  }
  return 0;
}
