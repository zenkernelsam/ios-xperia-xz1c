// _ngtcp2_cmemeq @ 0x10049763c
bool __fastcall ngtcp2_cmemeq(unsigned __int8 *a1, unsigned __int8 *a2, __int64 a3)
{
  int v3; // w8
  int v4; // w9
  int v5; // t1
  int v6; // t1

  if ( !a3 )
    return 1;
  v3 = 0;
  do
  {
    v5 = *a1++;
    v4 = v5;
    v6 = *a2++;
    v3 |= v6 ^ v4;
    --a3;
  }
  while ( a3 );
  return v3 == 0;
}
