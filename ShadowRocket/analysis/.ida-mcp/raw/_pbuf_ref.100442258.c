// _pbuf_ref @ 0x100442258
__int64 __fastcall pbuf_ref(__int64 result)
{
  if ( result )
    ++*(_BYTE *)(result + 22);
  return result;
}
