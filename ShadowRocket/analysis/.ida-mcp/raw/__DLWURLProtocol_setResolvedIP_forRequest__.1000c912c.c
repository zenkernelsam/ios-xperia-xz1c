// +[DLWURLProtocol setResolvedIP:forRequest:] @ 0x1000c912c
void __cdecl +[DLWURLProtocol setResolvedIP:forRequest:](id a1, SEL a2, id a3, id a4)
{
  +[NSURLProtocol setProperty:forKey:inRequest:](
    &OBJC_CLASS___NSURLProtocol,
    "setProperty:forKey:inRequest:",
    a3,
    CFSTR("kDLWURLProtocolResolvedIPKey"),
    a4);
}
