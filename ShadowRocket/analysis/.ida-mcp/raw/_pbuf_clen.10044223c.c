// _pbuf_clen @ 0x10044223c
__int64 __fastcall pbuf_clen(_QWORD *a1)
{
  unsigned __int16 i; // w8

  for ( i = 0; a1; a1 = (_QWORD *)*a1 )
    ++i;
  return i;
}
