// -[DLWScriptStream rejectNotAllowedData] @ 0x1000bcff8
id __cdecl -[DLWScriptStream rejectNotAllowedData](DLWScriptStream *self, SEL a2)
{
  char v3[168]; // [xsp+0h] [xbp-B0h] BYREF

  strcpy(
    v3,
    "<html><head><title>405 Not Allowed</title></head><body bgcolor=white><center><h1>405 Not Allowed</h1></center><hr><c"
    "enter>nginx/1.10.3</center></body></html>");
  return objc_autoreleaseReturnValue(
           objc_retainAutoreleasedReturnValue(
             -[DLWScriptStream httpResponseWithCode:contentType:body:contentLength:](
               self,
               "httpResponseWithCode:contentType:body:contentLength:",
               405,
               0,
               v3,
               157)));
}
