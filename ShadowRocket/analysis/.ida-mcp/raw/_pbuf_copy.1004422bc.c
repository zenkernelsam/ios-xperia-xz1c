// _pbuf_copy @ 0x1004422bc
__int64 __fastcall pbuf_copy(__int64 a1, __int64 a2)
{
  if ( a2 )
    return pbuf_copy_partial_pbuf(a1, a2, *(unsigned __int16 *)(a2 + 16), 0);
  else
    return 4294967280LL;
}
