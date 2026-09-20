// _ge25519_is_canonical @ 0x100415a04
bool __fastcall ge25519_is_canonical(unsigned __int8 *a1)
{
  unsigned __int8 v1; // w8
  __int64 v2; // x9

  v1 = ~a1[31] & 0x7F;
  v2 = 30;
  do
    v1 |= ~a1[v2--];
  while ( v2 );
  return ((((236 - *a1) & ((unsigned int)v1 - 1)) >> 8) & 1) == 0;
}
