// -[DLWTcpStream mitmSessionCanAcceptDataToClient:] @ 0x100185890 size=0x98
bool __cdecl -[DLWTcpStream mitmSessionCanAcceptDataToClient:](DLWTcpStream *self, SEL a2, id a3)
{
  id v4; // x19
  bool v5; // w20
  NSMutableData *v7; // x21

  v4 = objc_retain(a3);
  if ( self->mitmSSLRef && -[DLWTcpStream pcb](self, "pcb") && (-[DLWBaseStream flags](self, "flags") & 0x180) == 0 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpStream remainWriteData](self, "remainWriteData"));
    v5 = -[NSMutableData length](v7, "length") == 0;
    objc_release(v7);
  }
  else
  {
    v5 = 0;
  }
  objc_release(v4);
  return v5;
}