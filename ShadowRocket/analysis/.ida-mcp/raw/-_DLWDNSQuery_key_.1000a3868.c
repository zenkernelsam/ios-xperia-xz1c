// -[DLWDNSQuery key] @ 0x1000a3868
id __cdecl -[DLWDNSQuery key](DLWDNSQuery *self, SEL a2)
{
  return +[NSString stringWithFormat:](
           &OBJC_CLASS___NSString,
           "stringWithFormat:",
           CFSTR("%d:%hu"),
           -[DLWDNSQuery resolve](self, "resolve"),
           -[DLWDNSQuery queryId](self, "queryId"));
}
