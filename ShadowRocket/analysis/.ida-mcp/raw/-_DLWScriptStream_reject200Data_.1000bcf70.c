// -[DLWScriptStream reject200Data] @ 0x1000bcf70
id __cdecl -[DLWScriptStream reject200Data](DLWScriptStream *self, SEL a2)
{
  return -[DLWScriptStream httpResponseWithCode:contentType:body:contentLength:](
           self,
           "httpResponseWithCode:contentType:body:contentLength:",
           200,
           3,
           0,
           0);
}
