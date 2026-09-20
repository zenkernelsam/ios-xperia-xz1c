// -[DLWHTTPRewriteRule executeActionsForHTTPResponse:uuid:] @ 0x1001d84c0
bool __cdecl -[DLWHTTPRewriteRule executeActionsForHTTPResponse:uuid:](DLWHTTPRewriteRule *self, SEL a2, id a3, id a4)
{
  return -[DLWHTTPRewriteRule executeActionsForMessage:isRequest:uuid:](
           self,
           "executeActionsForMessage:isRequest:uuid:",
           a3,
           0,
           a4);
}
