// -[DLWWSBackend websocketNextReadLength] @ 0x1000abae4 size=0x8c
unsigned __int64 __cdecl -[DLWWSBackend websocketNextReadLength](DLWWSBackend *self, SEL a2)
{
  unsigned __int64 result; // x0
  int v4; // w9
  unsigned __int64 v5; // t2

  if ( !-[DLWWSBackend headerReceived](self, "headerReceived") )
    return 0;
  result = 0;
  HIDWORD(v5) = *((_BYTE *)&self->ws + 16) & 0x3F;
  LODWORD(v5) = HIDWORD(v5);
  v4 = v5 >> 1;
  if ( v4 > 5 )
  {
    if ( v4 == 6 )
    {
      return 4;
    }
    else if ( v4 == 8 )
    {
      return self->ws.bytes_remaining;
    }
  }
  else if ( v4 == 1 )
  {
    return 2;
  }
  else if ( v4 == 2 )
  {
    return 8;
  }
  return result;
}