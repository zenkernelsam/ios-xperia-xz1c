// -[DLWHTTPSession cachedHeaders] @ 0x1001bae7c size=0x54
const void *__cdecl -[DLWHTTPSession cachedHeaders](DLWHTTPSession *self, SEL a2)
{
  const void *result; // x0
  __int64 v4; // x0

  result = self->cachedHeaders;
  if ( !result )
  {
    v4 = objc_opt_class(&OBJC_CLASS___DLWHTTP2Session);
    -[DLWHTTPSession buildCachedHeaders:](self, "buildCachedHeaders:", objc_opt_isKindOfClass(self, v4) & 1);
    return self->cachedHeaders;
  }
  return result;
}