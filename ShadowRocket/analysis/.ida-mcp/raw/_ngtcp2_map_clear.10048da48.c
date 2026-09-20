// _ngtcp2_map_clear @ 0x10048da48
void __fastcall ngtcp2_map_clear(__int64 a1)
{
  if ( *(_QWORD *)(a1 + 40) )
  {
    bzero(*(void **)(a1 + 16), 1LL << *(_QWORD *)(a1 + 48));
    *(_QWORD *)(a1 + 40) = 0;
  }
}
