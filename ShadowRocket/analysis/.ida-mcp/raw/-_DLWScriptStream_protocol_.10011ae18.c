// -[DLWScriptStream protocol] @ 0x10011ae18
NSString *__cdecl -[DLWScriptStream protocol](DLWScriptStream *self, SEL a2)
{
  NSString *protocol; // x0
  __CFString *v4; // x0

  protocol = self->_protocol;
  if ( protocol )
  {
    v4 = objc_retain(protocol);
  }
  else
  {
    if ( (-[DLWBaseStream flags](self, "flags") & 0x800) != 0 )
      goto LABEL_8;
    if ( (-[DLWBaseStream flags](self, "flags") & 0x400) == 0 )
      goto LABEL_5;
    if ( (-[DLWBaseStream flags](self, "flags") & 0x1000) != 0 )
    {
      v4 = CFSTR("HTTP");
      return (NSString *)objc_autoreleaseReturnValue(v4);
    }
    if ( -[DLWScriptStream port](self, "port") == 443 )
LABEL_8:
      v4 = CFSTR("HTTPS");
    else
LABEL_5:
      v4 = CFSTR("TCP");
  }
  return (NSString *)objc_autoreleaseReturnValue(v4);
}
