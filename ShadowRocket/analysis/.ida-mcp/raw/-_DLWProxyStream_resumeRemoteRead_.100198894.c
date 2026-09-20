// -[DLWProxyStream resumeRemoteRead] @ 0x100198894
void __cdecl -[DLWProxyStream resumeRemoteRead](DLWProxyStream *self, SEL a2)
{
  if ( (-[DLWBaseStream flags](self, "flags") & 0x8000000) != 0 )
  {
    -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xF7FFFFFF);
    -[DLWProxyStream readRemoteData](self, "readRemoteData");
  }
}
