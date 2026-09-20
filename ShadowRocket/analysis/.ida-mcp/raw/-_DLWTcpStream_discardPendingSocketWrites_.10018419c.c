// -[DLWTcpStream discardPendingSocketWrites] @ 0x10018419c
void __cdecl -[DLWTcpStream discardPendingSocketWrites](DLWTcpStream *self, SEL a2)
{
  -[DLWTcpStream setPendingLength:](self, "setPendingLength:", 0);
  if ( (-[DLWTcpStream writeGeneration](self, "writeGeneration") & 0x80000000) == 0 )
  {
    -[DLWTcpStream setWriteGeneration:](
      self,
      "setWriteGeneration:",
      -[DLWTcpStream writeGeneration](self, "writeGeneration") + 1);
    if ( (-[DLWTcpStream writeGeneration](self, "writeGeneration") & 0x80000000) != 0 )
      -[DLWTcpStream close](self, "close");
  }
}
