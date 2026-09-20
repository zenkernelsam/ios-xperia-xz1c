// -[DLWScriptStream rejectArrayData] @ 0x1000bcf58
id __cdecl -[DLWScriptStream rejectArrayData](DLWScriptStream *self, SEL a2)
{
  return -[DLWScriptStream httpResponseWithCode:contentType:body:contentLength:](
           self,
           "httpResponseWithCode:contentType:body:contentLength:",
           200,
           1,
           "[]",
           2);
}
