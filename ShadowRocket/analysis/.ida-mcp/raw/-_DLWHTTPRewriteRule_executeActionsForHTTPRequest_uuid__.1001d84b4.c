// -[DLWHTTPRewriteRule executeActionsForHTTPRequest:uuid:] @ 0x1001d84b4
bool __cdecl -[DLWHTTPRewriteRule executeActionsForHTTPRequest:uuid:](DLWHTTPRewriteRule *self, SEL a2, id a3, id a4)
{
  return -[DLWHTTPRewriteRule executeActionsForMessage:isRequest:uuid:](
           self,
           "executeActionsForMessage:isRequest:uuid:",
           a3,
           1,
           a4);
}
