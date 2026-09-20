// -[DLWScriptStream rejectNoneData] @ 0x1000bcfe4
id __cdecl -[DLWScriptStream rejectNoneData](DLWScriptStream *self, SEL a2)
{
  return -[DLWScriptStream httpResponseWithCode:contentType:body:contentLength:](
           self,
           "httpResponseWithCode:contentType:body:contentLength:",
           404,
           0,
           0,
           0);
}
