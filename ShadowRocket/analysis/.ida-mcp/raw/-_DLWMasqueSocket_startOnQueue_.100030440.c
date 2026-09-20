// -[DLWMasqueSocket startOnQueue] @ 0x100030440
void __cdecl -[DLWMasqueSocket startOnQueue](DLWMasqueSocket *self, SEL a2)
{
  DLWLogger *v3; // x20
  NSString *v4; // x21

  if ( -[DLWMasqueSocket shouldStart](self, "shouldStart") )
  {
    -[DLWMasqueSocket setSessionState:](self, "setSessionState:", 1);
    ++self->_sessionGeneration;
    if ( byte_100804E10 == 1 )
    {
      v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v4 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
      -[DLWLogger log:format:](v3, "log:format:", 2, CFSTR("masque <%@> start"), v4);
      objc_release(v4);
      objc_release(v3);
    }
    -[DLWMasqueSocket setupSessionOnQueue](self, "setupSessionOnQueue");
  }
}
