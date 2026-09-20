// -[DLWScriptStream rejectGIFData] @ 0x1000bcf84
id __cdecl -[DLWScriptStream rejectGIFData](DLWScriptStream *self, SEL a2)
{
  _QWORD *v3; // x0

  v3 = (_QWORD *)sub_1000A52A8(self, a2);
  return -[DLWScriptStream httpResponseWithCode:contentType:body:contentLength:](
           self,
           "httpResponseWithCode:contentType:body:contentLength:",
           200,
           2,
           v3[1],
           *v3);
}
