// -[DLWTailscaleSocket stringWithIPAddress:] @ 0x10013ad84
id __cdecl -[DLWTailscaleSocket stringWithIPAddress:](DLWTailscaleSocket *self, SEL a2, const char *a3)
{
  const char *v4; // x1
  int v5; // w0
  _OWORD v7[3]; // [xsp+0h] [xbp-50h] BYREF

  memset(v7, 0, 46);
  if ( (unsigned int)sub_100136A84(a3, a2) )
  {
    v4 = a3 + 12;
    v5 = 2;
  }
  else
  {
    v5 = 30;
    v4 = a3;
  }
  inet_ntop(v5, v4, (char *)v7, 0x2Eu);
  if ( LOBYTE(v7[0]) )
    return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v7)));
  else
    return objc_autoreleaseReturnValue(0);
}
