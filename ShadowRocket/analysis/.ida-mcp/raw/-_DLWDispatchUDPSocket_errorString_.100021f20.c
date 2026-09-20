// -[DLWDispatchUDPSocket errorString] @ 0x100021f20 size=0x30
id __cdecl -[DLWDispatchUDPSocket errorString](DLWDispatchUDPSocket *self, SEL a2)
{
  return +[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", strerror(self->socketError));
}