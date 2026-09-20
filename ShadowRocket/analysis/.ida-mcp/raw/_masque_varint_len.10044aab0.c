// _masque_varint_len @ 0x10044aab0
__int64 __fastcall masque_varint_len(unsigned __int64 a1)
{
  __int64 v1; // x9
  __int64 v2; // x10

  v1 = 2;
  v2 = 4;
  if ( a1 >> 30 )
    v2 = 8LL * (a1 >> 62 == 0);
  if ( a1 >= 0x4000 )
    v1 = v2;
  if ( a1 >= 0x40 )
    return v1;
  else
    return 1;
}
