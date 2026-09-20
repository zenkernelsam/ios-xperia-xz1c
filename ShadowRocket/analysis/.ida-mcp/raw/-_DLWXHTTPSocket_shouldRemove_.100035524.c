// -[DLWXHTTPSocket shouldRemove] @ 0x100035524
bool __cdecl -[DLWXHTTPSocket shouldRemove](DLWXHTTPSocket *self, SEL a2)
{
  unsigned int v3; // w0
  unsigned int v4; // w20
  unsigned int v5; // w20
  double Current; // d8
  double v7; // d0

  if ( -[DLWXHTTPSocket count](self, "count") )
  {
    LOBYTE(v3) = 0;
  }
  else if ( -[DLWXHTTPSocket cMaxReuseTimes](self, "cMaxReuseTimes")
         && (v4 = -[DLWXHTTPSocket reuseTimes](self, "reuseTimes"),
             v4 >= -[DLWXHTTPSocket cMaxReuseTimes](self, "cMaxReuseTimes"))
         || -[DLWXHTTPSocket hMaxRequestTimes](self, "hMaxRequestTimes")
         && (v5 = -[DLWXHTTPSocket reuseTimes](self, "reuseTimes"),
             v5 >= -[DLWXHTTPSocket hMaxRequestTimes](self, "hMaxRequestTimes")) )
  {
    LOBYTE(v3) = 1;
  }
  else
  {
    v3 = -[DLWXHTTPSocket hMaxReusableSecs](self, "hMaxReusableSecs");
    if ( v3 )
    {
      Current = CFAbsoluteTimeGetCurrent();
      -[DLWXHTTPSocket startTime](self, "startTime");
      LOBYTE(v3) = Current - v7 > (double)-[DLWXHTTPSocket hMaxReusableSecs](self, "hMaxReusableSecs");
    }
  }
  return v3;
}
