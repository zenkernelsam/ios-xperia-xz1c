// _blake2s_final @ 0x100392de0
__int64 __fastcall blake2s_final(__int64 a1, __int64 a2)
{
  unsigned __int64 v4; // x9
  unsigned __int64 v5; // x8
  _BYTE *v6; // x8
  unsigned __int64 v7; // x9
  __int64 result; // x0
  int v9; // w8
  unsigned __int64 v10; // x9

  v4 = *(_QWORD *)(a1 + 104);
  v5 = (unsigned int)(*(_DWORD *)(a1 + 96) + v4);
  *(_DWORD *)(a1 + 96) = v5;
  if ( v4 > v5 )
    ++*(_DWORD *)(a1 + 100);
  if ( v4 <= 0x3F )
  {
    v6 = (_BYTE *)(a1 + v4);
    v7 = v4 + 1;
    do
    {
      *(_QWORD *)(a1 + 104) = v7;
      *v6++ = 0;
      ++v7;
    }
    while ( v7 != 65 );
  }
  result = sub_100392530(a1, &unk_10060AC48);
  if ( *(_QWORD *)(a1 + 112) )
  {
    v9 = 0;
    v10 = 0;
    do
    {
      *(_BYTE *)(a2 + v10) = *(_DWORD *)(a1 + 64 + (v10 & 0xFFFFFFFFFFFFFFFCLL)) >> (v9 & 0x18);
      ++v10;
      v9 += 8;
    }
    while ( v10 < *(_QWORD *)(a1 + 112) );
  }
  return result;
}
