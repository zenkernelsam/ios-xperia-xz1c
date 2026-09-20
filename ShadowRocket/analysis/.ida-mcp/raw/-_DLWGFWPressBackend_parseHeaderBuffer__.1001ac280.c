// -[DLWGFWPressBackend parseHeaderBuffer:] @ 0x1001ac280 size=0x13c
int __cdecl -[DLWGFWPressBackend parseHeaderBuffer:](DLWGFWPressBackend *self, SEL a2, wa_buf_s *a3)
{
  DLWLogger *v6; // x20
  DLWServer *v7; // x19
  NSString *v8; // x21

  -[DLWBackend setFlags:](self, "setFlags:", 1);
  if ( self->packet )
  {
    if ( a3->var2 <= 0x1D )
    {
      -[DLWGFWPressBackend storeBuffer:](self, "storeBuffer:", a3);
      return 0;
    }
    if ( (unsigned int)sub_1001B1838(self->decryptor, a3) != -1 && self->packet->var1 )
    {
      -[DLWBackend setFlags:](self, "setFlags:", 2);
      return -[DLWGFWPressBackend parseBuffer:](self, "parseBuffer:", a3);
    }
    if ( byte_100804E10 == 1 )
    {
      v6 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v7 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v8 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v7, "uuid"));
      -[DLWLogger log:format:](v6, "log:format:", 0, CFSTR("backend gfwpress <%@> invalid size"), v8);
      objc_release(v8);
      objc_release(v7);
      objc_release(v6);
    }
  }
  return -1;
}