// _nghttp3_get_uvarint @ 0x100464028
unsigned __int8 *__fastcall nghttp3_get_uvarint(unsigned __int64 *a1, unsigned __int8 *a2)
{
  unsigned __int64 v2; // x8
  unsigned int v3; // w9
  unsigned __int8 *v4; // x1
  int v5; // t1
  int v6; // t1
  __int64 v7; // t1

  v2 = *a2;
  v3 = (unsigned int)v2 >> 6;
  if ( (unsigned int)v2 >> 6 > 1 )
  {
    if ( v3 == 2 )
    {
      v5 = *(_DWORD *)a2;
      v4 = a2 + 4;
      v2 = bswap32(v5 & 0xFFFFFF3F);
    }
    else
    {
      v7 = *(_QWORD *)a2;
      v4 = a2 + 8;
      v2 = bswap64(v7 & 0xFFFFFFFFFFFFFF3FLL);
    }
  }
  else if ( v3 )
  {
    v6 = *(unsigned __int16 *)a2;
    v4 = a2 + 2;
    v2 = bswap32(v6 & 0xFFFFFF3F) >> 16;
  }
  else
  {
    v4 = a2 + 1;
  }
  *a1 = v2;
  return v4;
}
