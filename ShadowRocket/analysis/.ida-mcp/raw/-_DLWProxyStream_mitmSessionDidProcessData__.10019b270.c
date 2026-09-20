// -[DLWProxyStream mitmSessionDidProcessData:] @ 0x10019b270 size=0x3c
void __cdecl -[DLWProxyStream mitmSessionDidProcessData:](DLWProxyStream *self, SEL a2, id a3)
{
  if ( (-[DLWBaseStream flags](self, "flags", a3) & 0x1000000) == 0 )
    -[DLWProxyStream readLocalDataWithTag:maxLength:](self, "readLocalDataWithTag:maxLength:", -16, 2048);
}