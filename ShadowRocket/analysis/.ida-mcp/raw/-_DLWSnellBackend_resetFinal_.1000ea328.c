// -[DLWSnellBackend resetFinal] @ 0x1000ea328 size=0x54
void __cdecl -[DLWSnellBackend resetFinal](DLWSnellBackend *self, SEL a2)
{
  -[DLWSnellBackend setReceivedFinal:](self, "setReceivedFinal:", 0);
  if ( self->version <= 3u )
  {
    if ( self->decryptor.legacy )
      sub_100157B88();
  }
}