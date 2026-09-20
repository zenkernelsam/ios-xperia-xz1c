// -[DLWTcpStream srcIP] @ 0x100185808
id __cdecl -[DLWTcpStream srcIP](DLWTcpStream *self, SEL a2)
{
  NSString *v3; // x0
  NSString *srcIP; // x8
  __CFString *v5; // x0

  if ( !self->_srcIP && -[DLWTcpStream pcb](self, "pcb") )
  {
    v3 = objc_retainAutoreleasedReturnValue(
           +[NSString stringWithIpAddr:](
             &OBJC_CLASS___NSString,
             "stringWithIpAddr:",
             (char *)-[DLWTcpStream pcb](self, "pcb") + 24));
    srcIP = self->_srcIP;
    self->_srcIP = v3;
    objc_release(srcIP);
  }
  if ( self->_srcIP )
    v5 = (__CFString *)self->_srcIP;
  else
    v5 = &stru_100735290;
  return objc_retainAutoreleaseReturnValue(v5);
}
