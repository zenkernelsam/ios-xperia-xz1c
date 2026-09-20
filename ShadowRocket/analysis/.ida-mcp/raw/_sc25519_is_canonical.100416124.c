// _sc25519_is_canonical @ 0x100416124
bool __fastcall sc25519_is_canonical(__int64 a1)
{
  int v1; // w8
  int v2; // w9
  __int64 i; // x10
  int v4; // w12
  int v5; // w13

  v1 = 0;
  v2 = 1;
  for ( i = 31; i != -1; --i )
  {
    v4 = *(unsigned __int8 *)(a1 + i);
    v5 = byte_10065B8E0[i];
    v1 |= v2 & ((v4 - v5) >> 8);
    v2 &= ((v5 ^ v4) - 1) >> 8;
  }
  return (unsigned __int8)v1 != 0;
}
