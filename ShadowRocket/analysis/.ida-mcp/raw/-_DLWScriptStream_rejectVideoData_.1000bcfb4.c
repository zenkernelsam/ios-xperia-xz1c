// -[DLWScriptStream rejectVideoData] @ 0x1000bcfb4
id __cdecl -[DLWScriptStream rejectVideoData](DLWScriptStream *self, SEL a2)
{
  _QWORD *v3; // x0

  v3 = (_QWORD *)sub_1000A52B4(self, a2);
  return -[DLWScriptStream httpResponseWithCode:contentType:body:contentLength:](
           self,
           "httpResponseWithCode:contentType:body:contentLength:",
           200,
           4,
           v3[1],
           *v3);
}
