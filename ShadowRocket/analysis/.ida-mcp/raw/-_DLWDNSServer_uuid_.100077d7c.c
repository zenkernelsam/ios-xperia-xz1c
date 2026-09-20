// -[DLWDNSServer uuid] @ 0x100077d7c
id __cdecl -[DLWDNSServer uuid](DLWDNSServer *self, SEL a2)
{
  NSString *uuid; // x0
  NSString *v4; // x21
  NSString *v5; // x0
  NSString *v6; // x8

  uuid = self->_uuid;
  if ( !uuid )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer address](self, "address"));
    v5 = objc_retainAutoreleasedReturnValue(
           +[NSString stringWithFormat:](
             &OBJC_CLASS___NSString,
             "stringWithFormat:",
             CFSTR("%u"),
             -[NSString fnv1a32](v4, "fnv1a32")));
    v6 = self->_uuid;
    self->_uuid = v5;
    objc_release(v6);
    objc_release(v4);
    uuid = self->_uuid;
  }
  return objc_retainAutoreleaseReturnValue(uuid);
}
