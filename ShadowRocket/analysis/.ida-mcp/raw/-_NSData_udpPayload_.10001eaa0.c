// -[NSData udpPayload] @ 0x10001eaa0
id __cdecl -[NSData udpPayload](NSData *self, SEL a2)
{
  unsigned __int64 v3; // x20
  NSData *v4; // x0

  v3 = -[NSData udpHeaderLength](self, "udpHeaderLength");
  if ( -[NSData length](self, "length") <= v3 )
    v4 = objc_retainAutoreleasedReturnValue(+[NSData data](&OBJC_CLASS___NSData, "data"));
  else
    v4 = objc_retainAutoreleasedReturnValue(-[NSData subdataWithRange:](self, "subdataWithRange:", v3, (char *)-[NSData length](self, "length") - v3));
  return objc_autoreleaseReturnValue(v4);
}
