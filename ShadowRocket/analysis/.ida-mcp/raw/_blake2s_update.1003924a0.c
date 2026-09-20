// _blake2s_update @ 0x1003924a0
__int64 __fastcall blake2s_update(__int64 result, char *a2, __int64 a3)
{
  __int64 v3; // x19
  __int64 v5; // x21
  __int64 v6; // x8
  unsigned int v7; // w8
  char v8; // t1

  if ( a3 )
  {
    v3 = a3;
    v5 = result;
    do
    {
      v6 = *(_QWORD *)(v5 + 104);
      if ( v6 == 64 )
      {
        v7 = *(_DWORD *)(v5 + 96);
        *(_DWORD *)(v5 + 96) = v7 + 64;
        if ( v7 >= 0xFFFFFFC0 )
          ++*(_DWORD *)(v5 + 100);
        result = sub_100392530(v5, &unk_10060AC40);
        v6 = 0;
        *(_QWORD *)(v5 + 104) = 0;
      }
      v8 = *a2++;
      *(_QWORD *)(v5 + 104) = v6 + 1;
      *(_BYTE *)(v5 + v6) = v8;
      --v3;
    }
    while ( v3 );
  }
  return result;
}
