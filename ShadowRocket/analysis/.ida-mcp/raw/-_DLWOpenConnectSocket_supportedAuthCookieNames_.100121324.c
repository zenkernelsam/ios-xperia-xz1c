// -[DLWOpenConnectSocket supportedAuthCookieNames] @ 0x100121324
id __cdecl -[DLWOpenConnectSocket supportedAuthCookieNames](DLWOpenConnectSocket *self, SEL a2)
{
  _QWORD v3[5]; // [xsp+0h] [xbp-30h] BYREF

  v3[0] = CFSTR("webvpn");
  v3[1] = CFSTR("webvpnlogin");
  v3[2] = CFSTR("webvpncontext");
  v3[3] = CFSTR("webvpnLang");
  v3[4] = CFSTR("webvpnSharePoint");
  return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", v3, 5)));
}
