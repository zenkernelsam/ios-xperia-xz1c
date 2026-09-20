// -[DLWDNSLookupResultCollector init] @ 0x1000d9488
DLWDNSLookupResultCollector *__cdecl -[DLWDNSLookupResultCollector init](DLWDNSLookupResultCollector *self, SEL a2)
{
  DLWDNSLookupResultCollector *result; // x0
  objc_super v3; // [xsp+0h] [xbp-10h] BYREF

  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWDNSLookupResultCollector;
  result = -[DLWDNSLookupResultCollector init](&v3, "init");
  if ( result )
    result->_state = 7;
  return result;
}
