// -[DLWScriptStream rejectDictData] @ 0x1000bcf40
id __cdecl -[DLWScriptStream rejectDictData](DLWScriptStream *self, SEL a2)
{
  return -[DLWScriptStream httpResponseWithCode:contentType:body:contentLength:](
           self,
           "httpResponseWithCode:contentType:body:contentLength:",
           200,
           1,
           "{}",
           2);
}
