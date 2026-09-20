// -[DLWMieruSession parseMetadataBytes:length:] @ 0x10009eb94 size=0xb0
$993F955CB88D8405B38E71BDEEC0F076 *__cdecl -[DLWMieruSession parseMetadataBytes:length:](
        $993F955CB88D8405B38E71BDEEC0F076 *__return_ptr retstr,
        DLWMieruSession *self,
        SEL a3,
        const void *a4,
        unsigned __int64 a5)
{
  int v5; // w9
  unsigned __int8 v6; // w9

  *(_QWORD *)&retstr->var0 = 0;
  *(_QWORD *)&retstr->var4 = 0;
  *(_QWORD *)&retstr->var6 = 0;
  if ( a5 == 32 )
  {
    v5 = *(unsigned __int8 *)a4;
    retstr->var2 = v5;
    retstr->var0 = 1;
    *(int8x8_t *)&retstr->var3 = vrev32_s8(*(int8x8_t *)((char *)a4 + 6));
    if ( (unsigned int)(v5 - 2) > 3 )
    {
      if ( (unsigned int)(v5 - 6) > 3 )
      {
        retstr->var0 = 0;
        return ($993F955CB88D8405B38E71BDEEC0F076 *)self;
      }
      retstr->var5 = bswap32(*(_DWORD *)((char *)a4 + 14));
      retstr->var6 = bswap32(*((unsigned __int16 *)a4 + 9)) >> 16;
      *(_WORD *)&retstr->var7 = *((_WORD *)a4 + 10);
      retstr->var9 = bswap32(*((unsigned __int16 *)a4 + 11)) >> 16;
      v6 = *((_BYTE *)a4 + 24);
    }
    else
    {
      retstr->var1 = 1;
      retstr->var11 = *((_BYTE *)a4 + 14);
      retstr->var9 = bswap32(*(unsigned __int16 *)((char *)a4 + 15)) >> 16;
      v6 = *((_BYTE *)a4 + 17);
    }
    retstr->var10 = v6;
  }
  return ($993F955CB88D8405B38E71BDEEC0F076 *)self;
}