// -[DLWProxyStream resumeLocalRead] @ 0x100198824
void __cdecl -[DLWProxyStream resumeLocalRead](DLWProxyStream *self, SEL a2)
{
  if ( (-[DLWBaseStream flags](self, "flags") & 0x2000000) != 0 )
  {
    -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xFDFFFFFF);
    -[DLWProxyStream readLocalData](self, "readLocalData");
  }
}
