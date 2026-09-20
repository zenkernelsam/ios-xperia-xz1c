// -[DLWXHTTPSocket isAvailable] @ 0x100035454
bool __cdecl -[DLWXHTTPSocket isAvailable](DLWXHTTPSocket *self, SEL a2)
{
  unsigned __int64 v3; // x20
  unsigned int v4; // w20
  unsigned int v5; // w20
  double Current; // d8
  double v7; // d0

  v3 = -[DLWXHTTPSocket count](self, "count");
  if ( v3 >= -[DLWXHTTPSocket maxConcurrency](self, "maxConcurrency") )
    return 0;
  if ( -[DLWXHTTPSocket cMaxReuseTimes](self, "cMaxReuseTimes") )
  {
    v4 = -[DLWXHTTPSocket reuseTimes](self, "reuseTimes");
    if ( v4 >= -[DLWXHTTPSocket cMaxReuseTimes](self, "cMaxReuseTimes") )
      return 0;
  }
  if ( -[DLWXHTTPSocket hMaxRequestTimes](self, "hMaxRequestTimes") )
  {
    v5 = -[DLWXHTTPSocket reuseTimes](self, "reuseTimes");
    if ( v5 >= -[DLWXHTTPSocket hMaxRequestTimes](self, "hMaxRequestTimes") )
      return 0;
  }
  if ( !-[DLWXHTTPSocket hMaxReusableSecs](self, "hMaxReusableSecs") )
    return 1;
  Current = CFAbsoluteTimeGetCurrent();
  -[DLWXHTTPSocket startTime](self, "startTime");
  return Current - v7 < (double)-[DLWXHTTPSocket hMaxReusableSecs](self, "hMaxReusableSecs");
}
