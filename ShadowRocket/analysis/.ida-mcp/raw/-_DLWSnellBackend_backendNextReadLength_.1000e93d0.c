// -[DLWSnellBackend backendNextReadLength] @ 0x1000e93d0 size=0x78
unsigned __int64 __cdecl -[DLWSnellBackend backendNextReadLength](DLWSnellBackend *self, SEL a2)
{
  unsigned __int8 v4; // w20
  unsigned __int8 v5; // w0

  if ( -[DLWSnellBackend usesSessionCrypto](self, "usesSessionCrypto") || self->version > 3u )
    return 0;
  v4 = (unsigned __int8)-[DLWBackend flags](self, "flags");
  v5 = (unsigned __int8)-[DLWBackend flags](self, "flags");
  if ( (v4 & 4) == 0 )
  {
    if ( (v5 & 8) == 0 )
      return sub_100157B50(self->decryptor.legacy);
    return 0;
  }
  if ( (v5 & 1) == 0 )
    return 0;
  return sub_100157B50(self->decryptor.legacy);
}